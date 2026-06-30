FROM debian:bookworm-slim
RUN apt-get update && apt-get install -y gcc && rm -rf /var/lib/apt/lists/*
WORKDIR /app
COPY server.c .
RUN gcc -Wall -Wextra -o server server.c
COPY index.html .
COPY style.css .
EXPOSE 8080
CMD ["./server"]
