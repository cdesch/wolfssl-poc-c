# WolfSSL POC - Quick Reference

## Setup & Start

```bash
# Quick start (recommended)
./start.sh

# Or manually
docker-compose up --build
```

## Essential Commands

```bash
# View all logs
docker-compose logs -f

# Run tests
docker exec -it wolfssl-client-c /app/wolfssl-client

# Stop everything
docker-compose down

# Clean and rebuild
docker-compose down -v
rm -rf certs/*
docker-compose up --build
```

## Using Make

```bash
make up              # Start services
make logs            # View logs
make test            # Run tests
make verify-certs    # Check certificates
make clean           # Remove everything
make rebuild         # Clean rebuild
```

## Test from Host

```bash
curl --cacert certs/ca-cert.pem \
     --cert certs/client-cert.pem \
     --key certs/client-key.pem \
     https://localhost:8443/

# Different endpoints
curl [...] https://localhost:8443/health
curl [...] https://localhost:8443/info
```

## Inspect Certificates

```bash
# List certificates
ls -lh certs/

# View details
openssl x509 -in certs/ca-cert.pem -text -noout
openssl x509 -in certs/server-cert.pem -text -noout

# Verify chain
openssl verify -CAfile certs/ca-cert.pem certs/server-cert.pem
```

## Interactive Access

```bash
# Client shell
docker exec -it wolfssl-client-c /bin/bash

# Server shell
docker exec -it wolfssl-server-c /bin/bash
```

## Architecture

```
CA → Generates certificates
  ├─ ca-cert.pem (Root CA)
  ├─ server-cert.pem + server-key.pem
  └─ client-cert.pem + client-key.pem

Server → C HTTPS server (port 8443)
  ├─ Requires client certificate
  ├─ Endpoints: /, /health, /info
  └─ Uses WolfSSL for encryption

Client → C HTTPS client
  ├─ Presents client certificate
  ├─ Verifies server certificate
  └─ Makes encrypted requests
```

## Troubleshooting

**Port conflict**: Change `8443:8443` in docker-compose.yml
**Certificates missing**: `docker-compose run ca /ca/generate-certs.sh`
**Connection refused**: Check `docker-compose logs server`
**Network issues**: `docker exec -it wolfssl-client-c ping server`
