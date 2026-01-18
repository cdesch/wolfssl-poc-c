# WolfSSL Docker POC

A complete proof-of-concept demonstrating secure HTTPS communication using WolfSSL in Docker containers with mutual TLS authentication.

## Quick

```shell
make build # or 'docker-compose build'
docker compose up
## In separate terminal
docker exec -it wolfssl-client-c /app/wolfssl-client
```

## Overview

This POC consists of three Docker containers:

1. **CA Container**: Generates a Certificate Authority and issues certificates for server and client
2. **Server Container**: C HTTPS server secured with WolfSSL
3. **Client Container**: C client that makes encrypted requests to the server

## Architecture

```
┌─────────────┐
│ CA Container│
│ (generates) │
└──────┬──────┘
       │
       ├─── Creates: ca-cert.pem, ca-key.pem
       ├─── Issues: server-cert.pem, server-key.pem
       └─── Issues: client-cert.pem, client-key.pem

┌──────────────────┐          ┌──────────────────┐
│ Server Container │◄────────►│ Client Container │
│ (Python + SSL)   │   TLS    │ (Python + SSL)   │
│ Port: 8443       │  Mutual  │                  │
│                  │   Auth   │                  │
└──────────────────┘          └──────────────────┘
```

## Prerequisites

- Docker
- Docker Compose

## Quick Start

1. **Clone or download this POC**

2. **Navigate to the project directory**:

```bash
cd wolfssl-poc-c
```

3. **Start the entire stack**:

```bash
docker-compose up --build
```

This will:

- Build all three containers
- Generate certificates via the CA
- Start the server
- Run client tests automatically

4. **View the output** to see the successful encrypted communication

## What Happens

### Certificate Generation (CA Container)

The CA container automatically generates:

- **Root CA Certificate**: Signs all other certificates
- **Server Certificate**: Used by the HTTPS server
- **Client Certificate**: Used by the client for mutual TLS

All certificates are stored in the `./certs` directory and shared via Docker volumes.

### Server (C + WolfSSL)

The server:

- Written in C using WolfSSL library directly
- Listens on port 8443
- Requires client certificates (mutual TLS)
- Responds to HTTP requests over encrypted connections
- Provides multiple endpoints: `/`, `/health`, `/info`

### Client (C + WolfSSL)

The client:

- Written in C using WolfSSL library directly
- Connects to the server using its certificate
- Makes HTTPS requests to test endpoints
- Verifies the server's certificate
- Displays detailed connection information

## Manual Testing

After the initial automated tests, you can run additional tests:

```bash
# Run the test suite again
docker exec -it wolfssl-client-c /app/wolfssl-client

# Open an interactive shell in the client
docker exec -it wolfssl-client-c /bin/bash

# Then manually run the client
/app/wolfssl-client
```

## Inspecting Certificates

View the generated certificates:

```bash
# List all certificates
ls -lh certs/

# View CA certificate details
openssl x509 -in certs/ca-cert.pem -text -noout

# View server certificate details
openssl x509 -in certs/server-cert.pem -text -noout

# View client certificate details
openssl x509 -in certs/client-cert.pem -text -noout

# Verify certificate chain
openssl verify -CAfile certs/ca-cert.pem certs/server-cert.pem
openssl verify -CAfile certs/ca-cert.pem certs/client-cert.pem
```

## Testing from Host Machine

You can also test the server from your host machine using curl:

```bash
# Test with client certificate
curl --cacert certs/ca-cert.pem \
     --cert certs/client-cert.pem \
     --key certs/client-key.pem \
     https://localhost:8443/

# Test different endpoints
curl --cacert certs/ca-cert.pem \
     --cert certs/client-cert.pem \
     --key certs/client-key.pem \
     https://localhost:8443/health

curl --cacert certs/ca-cert.pem \
     --cert certs/client-cert.pem \
     --key certs/client-key.pem \
     https://localhost:8443/info
```

## Container Management

```bash
# Start the stack
docker-compose up -d

# View logs
docker-compose logs -f

# View specific container logs
docker-compose logs -f server
docker-compose logs -f client

# Stop the stack
docker-compose down

# Rebuild after changes
docker-compose up --build

# Clean up everything (including certificates)
docker-compose down -v
rm -rf certs/*
```

## Directory Structure

```
wolfssl-poc/
├── docker-compose.yml          # Orchestrates all containers
├── certs/                      # Generated certificates (created at runtime)
├── ca/
│   ├── Dockerfile              # CA container image
│   └── generate-certs.sh       # Certificate generation script
├── server/
│   ├── Dockerfile              # Server container image
│   ├── server.c                # C HTTPS server with WolfSSL
│   └── Makefile                # Build configuration
├── client/
│   ├── Dockerfile              # Client container image
│   ├── client.c                # C HTTPS client with WolfSSL
│   ├── Makefile                # Build configuration
│   └── run-tests.sh            # Automated test runner
└── README.md                   # This file
```

## Key Features

### Mutual TLS Authentication

Both client and server verify each other's certificates, providing strong authentication.

### WolfSSL Integration

Direct C implementation using the WolfSSL library for optimal performance and reliability.

### Certificate Management

Shows a complete PKI setup with CA, server, and client certificates.

### Docker Networking

Containers communicate over a private Docker network with proper DNS resolution.

### Volume Sharing

Certificates are generated once and shared across containers via volumes.

## Security Features

- **TLS 1.2**: Modern, secure protocol version
- **Certificate-based authentication**: Both client and server authenticated
- **Private key protection**: Keys stored with restricted permissions
- **Certificate validation**: Full chain verification
- **Isolated network**: Containers communicate on private network

## Troubleshooting

### Certificates not generated

```bash
# Check CA container logs
docker-compose logs ca

# Manually regenerate
docker-compose run ca /ca/generate-certs.sh
```

### Server won't start

```bash
# Check server logs
docker-compose logs server

# Verify certificates exist
ls -l certs/
```

### Client connection fails

```bash
# Check client logs
docker-compose logs client

# Verify network connectivity
docker exec -it wolfssl-client-c ping server
```

### Port already in use

If port 8443 is already in use, modify `docker-compose.yml`:

```yaml
ports:
  - "9443:8443" # Use different host port
```

## Customization

### Change TLS Version

Edit server.c and client.c to use TLS 1.3:

```c
ctx = wolfSSL_CTX_new(wolfTLSv1_3_server_method());  // server
ctx = wolfSSL_CTX_new(wolfTLSv1_3_client_method());  // client
```

### Add More Endpoints

Edit server.c's `get_response_body` function to add new paths.

### Adjust Certificate Validity

Edit `ca/generate-certs.sh` and change the `-days` parameter.

## Learning Resources

- [WolfSSL Documentation](https://www.wolfssl.com/documentation/)
- [WolfSSL Examples](https://github.com/wolfSSL/wolfssl-examples)
- [TLS/SSL Fundamentals](https://en.wikipedia.org/wiki/Transport_Layer_Security)
- [WolfSSL API Reference](https://www.wolfssl.com/doxygen/)

## License

This POC is provided as-is for educational purposes.

## Next Steps

To extend this POC:

1. Add more complex API endpoints
2. Implement token-based authentication
3. Add database integration
4. Create a web UI
5. Add monitoring and logging
6. Implement certificate rotation
7. Add load balancing with multiple servers

Enjoy secure communication with WolfSSL!
