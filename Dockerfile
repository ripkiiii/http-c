FROM gcc:latest AS builder
WORKDIR /app
COPY server.c .
RUN gcc -Wall -Wextra -o server server.c

FROM debian:bookworm-slim
WORKDIR /app
COPY --from=builder /app/server .
COPY index.html .
COPY style.css .
EXPOSE 8080
CMD ["./server"]
