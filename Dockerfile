
FROM debian:bookworm-slim

RUN apt-get update && apt-get install -y --no-install-recommends \
    build-essential \
    curl \
    ca-certificates \
    && rm -rf /var/lib/apt/lists/*

WORKDIR /app

COPY . .

RUN curl -fsSL https://raw.githubusercontent.com/cesanta/mongoose/7.13/mongoose.c -o mongoose.c \
 && curl -fsSL https://raw.githubusercontent.com/cesanta/mongoose/7.13/mongoose.h -o mongoose.h \
 && make

ENV PORT=8000

EXPOSE 8000

CMD ["./server"]
