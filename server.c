/* Student Attendance Analyzer - C backend using Mongoose (Cesanta) web server.
   Build: see Makefile. Needs mongoose.c + mongoose.h (v7.13+) in this folder. */
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include "mongoose.h"

#define MAX 80
#define SUBJECTS 5
#define TOTAL_CLASSES 60
#define LIMIT 75.0f
#define WARN_LIMIT 65.0f
#define DATA_FILE "attendance.txt"

struct Student { char name[30]; int attended[SUBJECTS]; };
static struct Student s[MAX];
static int count = 0;
static char buf[131072];
static int len;
#define OUT(...) do { if (len < (int) sizeof(buf) - 1) len += snprintf(buf + len, sizeof(buf) - len, __VA_ARGS__); } while (0)

static float subjectPercent(int a) { return a * 100.0f / TOTAL_CLASSES; }
static int totalAttended(struct Student *st) { int i, sum = 0; for (i = 0; i < SUBJECTS; i++) sum += st->attended[i]; return sum; }
static float overallPercent(struct Student *st) { return totalAttended(st) * 100.0f / (TOTAL_CLASSES * SUBJECTS); }
static const char *getStatus(float p) { return p >= LIMIT ? "SAFE" : p >= WARN_LIMIT ? "WARNING" : "DANGER"; }

static void saveToFile(void) {
  FILE *fp = fopen(DATA_FILE, "w");
  int i, j;
  if (!fp) return;
  for (i = 0; i < count; i++) {
    fprintf(fp, "%s", s[i].name);
    for (j = 0; j < SUBJECTS; j++) fprintf(fp, " %d", s[i].attended[j]);
    fprintf(fp, "\n");
  }
  fclose(fp);
}

static void loadFromFile(void) {
  FILE *fp = fopen(DATA_FILE, "r");
  if (!fp) return;
  while (count < MAX && fscanf(fp, "%29s %d %d %d %d %d", s[count].name, &s[count].attended[0],
         &s[count].attended[1], &s[count].attended[2], &s[count].attended[3], &s[count].attended[4]) == 6) count++;
  fclose(fp);
  printf("Loaded %d student(s) from %s\n", count, DATA_FILE);
}

static void studentsJson(void) {
  int i, j, need = (3 * TOTAL_CLASSES + 3) / 4; /* ceil(75% of total) */
  len = 0; OUT("[");
  for (i = 0; i < count; i++) {
    float p = overallPercent(&s[i]);
    OUT("%s{\"name\":\"%s\",\"total\":%d,\"overall\":%.2f,\"status\":\"%s\",\"subjects\":[",
        i ? "," : "", s[i].name, totalAttended(&s[i]), p, getStatus(p));
    for (j = 0; j < SUBJECTS; j++) {
      int a = s[i].attended[j]; float sp = subjectPercent(a);
      OUT("%s{\"a\":%d,\"p\":%.1f,\"k\":\"%s\",\"n\":%d}", j ? "," : "", a, sp,
          sp >= LIMIT ? "safe" : "low", sp >= LIMIT ? a - need : need - a);
    }
    OUT("]}");
  }
  OUT("]");
}

static void summaryJson(void) {
  int i, j, top = 0, low = 0, danger = 0;
  float sum = 0;
  len = 0;
  for (i = 0; i < count; i++) {
    float p = overallPercent(&s[i]); sum += p;
    if (p > overallPercent(&s[top])) top = i;
    if (p < overallPercent(&s[low])) low = i;
    if (p < LIMIT) danger++;
  }
  OUT("{\"count\":%d,\"avg\":%.2f,\"danger\":%d,", count, count ? sum / count : 0.0f, danger);
  OUT("\"top\":{\"name\":\"%s\",\"p\":%.2f},", count ? s[top].name : "-", count ? overallPercent(&s[top]) : 0.0f);
  OUT("\"low\":{\"name\":\"%s\",\"p\":%.2f},\"subAvg\":[", count ? s[low].name : "-", count ? overallPercent(&s[low]) : 0.0f);
  for (j = 0; j < SUBJECTS; j++) {
    float ss = 0;
    for (i = 0; i < count; i++) ss += subjectPercent(s[i].attended[j]);
    OUT("%s%.2f", j ? "," : "", count ? ss / count : 0.0f);
  }
  OUT("]}");
}

static void fail(struct mg_connection *c, const char *msg) {
  mg_http_reply(c, 400, "Content-Type: application/json\r\n", "{\"error\":\"%s\"}", msg);
}

static void handler(struct mg_connection *c, int ev, void *ev_data) {
  struct mg_http_message *hm;
  const char *H = "Content-Type: application/json\r\n";
  int post;
  if (ev != MG_EV_HTTP_MSG) return;
  hm = (struct mg_http_message *) ev_data;
  post = mg_strcmp(hm->method, mg_str("POST")) == 0;

  if (mg_http_match_uri(hm, "/api/students")) {
    if (post) {                                    /* add student */
      char *name = mg_json_get_str(hm->body, "$.name");
      int j, v[SUBJECTS], k;
      if (count >= MAX) { free(name); return fail(c, "Student list is full!"); }
      if (!name || !*name) { free(name); return fail(c, "Name is required."); }
      for (j = 0; j < SUBJECTS; j++) {
        char path[32]; snprintf(path, sizeof(path), "$.attended[%d]", j);
        v[j] = (int) mg_json_get_long(hm->body, path, -1);
        if (v[j] < 0 || v[j] > TOTAL_CLASSES) { free(name); return fail(c, "Attendance must be between 0 and 60 for every subject."); }
      }
      strncpy(s[count].name, name, 29); s[count].name[29] = 0;
      for (k = 0; s[count].name[k]; k++) {         /* no spaces / quotes, like the original */
        char ch = s[count].name[k];
        if (!((ch >= 'a' && ch <= 'z') || (ch >= 'A' && ch <= 'Z') || (ch >= '0' && ch <= '9') || ch == '-')) s[count].name[k] = '_';
      }
      for (j = 0; j < SUBJECTS; j++) s[count].attended[j] = v[j];
      count++; free(name); saveToFile();
      mg_http_reply(c, 200, H, "{\"ok\":true}");
    } else { studentsJson(); mg_http_reply(c, 200, H, "%s", buf); }
  } else if (mg_http_match_uri(hm, "/api/summary")) {
    summaryJson(); mg_http_reply(c, 200, H, "%s", buf);
  } else if (mg_http_match_uri(hm, "/api/mark") && post) {   /* mark today's attendance */
    int i, sub = (int) mg_json_get_long(hm->body, "$.subject", 0) - 1;
    if (sub < 0 || sub >= SUBJECTS) return fail(c, "Invalid subject number.");
    for (i = 0; i < count; i++) {
      char path[32]; snprintf(path, sizeof(path), "$.present[%d]", i);
      if (mg_json_get_long(hm->body, path, 0) == 1 && s[i].attended[sub] < TOTAL_CLASSES) s[i].attended[sub]++;
    }
    saveToFile(); mg_http_reply(c, 200, H, "{\"ok\":true}");
  } else if (mg_http_match_uri(hm, "/api/delete") && post) {
    int i, idx = (int) mg_json_get_long(hm->body, "$.index", -1);
    if (idx < 0 || idx >= count) return fail(c, "Student not found.");
    for (i = idx; i < count - 1; i++) s[i] = s[i + 1];
    count--; saveToFile(); mg_http_reply(c, 200, H, "{\"ok\":true}");
  } else {
    struct mg_http_serve_opts opts = {0};
    opts.root_dir = "./public";
    mg_http_serve_dir(c, hm, &opts);
  }
}

int main(void) {
  struct mg_mgr mgr;
  char address[64];
  const char *port = getenv("PORT");
  loadFromFile();
  mg_mgr_init(&mgr);
  snprintf(address, sizeof(address), "http://0.0.0.0:%s", port && *port ? port : "8000");
  if (mg_http_listen(&mgr, address, handler, NULL) == NULL) {
    fprintf(stderr, "Could not start HTTP server on %s\n", address);
    mg_mgr_free(&mgr);
    return 1;
  }
  printf("Attendance Analyzer running on %s\n", address);
  for (;;) mg_mgr_poll(&mgr, 100);
  return 0;
}
