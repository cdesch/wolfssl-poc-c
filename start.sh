#!/bin/bash

set -e

echo "========================================="
echo "WolfSSL Docker POC - Quick Start"
echo "========================================="
echo ""

# Check if Docker is running
if ! docker info > /dev/null 2>&1; then
    echo "ERROR: Docker is not running. Please start Docker first."
    exit 1
fi

# Check if docker-compose is available
if ! command -v docker-compose &> /dev/null; then
    echo "ERROR: docker-compose is not installed."
    exit 1
fi

echo "Building containers..."
docker-compose build

echo ""
echo "Starting services..."
docker-compose up -d

echo ""
echo "Waiting for services to be ready..."
sleep 8

echo ""
echo "========================================="
echo "Services are running!"
echo "========================================="
echo ""
echo "Viewing client test output..."
echo ""

# Show client logs
docker-compose logs client

echo ""
echo "========================================="
echo "Setup Complete!"
echo "========================================="
echo ""
echo "Available commands:"
echo "  make logs          - View all logs"
echo "  make test          - Run tests again"
echo "  make verify-certs  - Verify certificates"
echo "  make down          - Stop all services"
echo "  make clean         - Clean everything"
echo ""
echo "Or use Docker commands directly:"
echo "  docker-compose logs -f           - Follow logs"
echo "  docker exec -it wolfssl-client-c /app/wolfssl-client"
echo "  docker exec -it wolfssl-server-c /bin/bash"
echo ""
echo "Test from host with curl:"
echo "  curl --cacert certs/ca-cert.pem \\"
echo "       --cert certs/client-cert.pem \\"
echo "       --key certs/client-key.pem \\"
echo "       https://localhost:8443/"
echo ""
