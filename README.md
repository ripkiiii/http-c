# HTTP-C

A minimal HTTP server written in C using POSIX sockets, maintained as a hands-on DevOps and systems engineering lab.

[![HTTP-C DevOps Lab](https://github.com/ripkiiii/http-c/actions/workflows/http-c-lab.yml/badge.svg?branch=lab/devops)](https://github.com/ripkiiii/http-c/actions/workflows/http-c-lab.yml)

## Overview

HTTP-C explores how a web server works below the framework layer and how a small application can be built, containerized, tested, and operated through an automated pipeline.

### Features

- TCP socket-based HTTP server written in C
- Fork-based request handling
- Static HTML and CSS serving
- Basic query parameter handling
- HTTP status responses and request access logs
- Configurable port through the `PORT` environment variable
- Docker-based containerization and automated smoke testing

## Architecture

```text
HTTP client
    |
    v
Linux container (port 8080)
    |
    v
C HTTP server
    |-- Request handling
    |-- Static files
    |-- Access logs
```

## DevOps Pipeline

GitHub Actions runs the workflow on a hosted Linux runner.

| Stage | Description |
| --- | --- |
| Source check | Compile the C server with compiler warnings enabled |
| Image build | Build the Docker image |
| Container startup | Run an isolated container bound to runner localhost |
| Readiness | Wait until the server accepts HTTP requests |
| Smoke test | Verify HTTP 200 and 404 responses |
| Diagnostics | Collect container status and access logs |
| Cleanup | Remove the test container even if a step fails |

**Verified result:** [GitHub Actions run #52527886205](https://github.com/ripkiiii/http-c/actions/runs/52527886205) completed successfully on 29 December 2026. The pipeline validates containers in CI; it does not deploy to a public production environment.

## Run Locally with Docker

```bash
docker build -t http-c-lab .
docker run --rm --cap-drop ALL --security-opt no-new-privileges \
  -p 127.0.0.1:8080:8080 http-c-lab
```

Open `http://127.0.0.1:8080` or verify the response:

```bash
curl -i http://127.0.0.1:8080/
curl -i http://127.0.0.1:8080/about
curl -i http://127.0.0.1:8080/does-not-exist
```

## Repository Structure

```text
http-c/
├── server.c
├── index.html
├── style.css
├── Makefile
├── Dockerfile
└── .github/
    └── workflows/
        └── http-c-lab.yml
```

## Learning Goals

- Linux and networking fundamentals
- Container build and runtime lifecycle
- CI/CD workflow design and quality gates
- HTTP health verification, logging, and troubleshooting
- Safe isolation and resource cleanup

## Roadmap

- [ ] Improve request parser and server hardening
- [ ] Add automated regression tests
- [ ] Add metrics, health endpoints, and monitoring
- [ ] Practice controlled deployment and rollback

## Disclaimer

This is an experimental educational project, not a production-ready HTTP server. Run it only in an isolated local or CI environment. Public deployment requires further security, reliability, and performance validation.

---

Built for learning by Rifky.
