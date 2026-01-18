#!/bin/bash

echo "Waiting for server to be ready..."
sleep 5

echo "Running WolfSSL client tests..."
/app/wolfssl-client

echo ""
echo "Tests complete. Container will keep running for manual testing."
echo "You can run additional tests with:"
echo "  docker exec -it wolfssl-client /app/wolfssl-client"
echo ""
echo "Or open an interactive shell with:"
echo "  docker exec -it wolfssl-client /bin/bash"
echo ""

# Keep container running
tail -f /dev/null
