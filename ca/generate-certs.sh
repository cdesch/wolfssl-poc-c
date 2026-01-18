#!/bin/bash

set -e

echo "========================================="
echo "WolfSSL Certificate Authority Setup"
echo "========================================="

CERTS_DIR="/certs"
mkdir -p "$CERTS_DIR"

# Check if certificates already exist
if [ -f "$CERTS_DIR/ca-cert.pem" ] && [ -f "$CERTS_DIR/server-cert.pem" ] && [ -f "$CERTS_DIR/client-cert.pem" ]; then
    echo "Certificates already exist. Skipping generation."
    exit 0
fi

echo "Generating Certificate Authority..."

# Generate CA private key
openssl genrsa -out "$CERTS_DIR/ca-key.pem" 2048

# Generate CA certificate
openssl req -new -x509 -days 3650 -key "$CERTS_DIR/ca-key.pem" \
    -out "$CERTS_DIR/ca-cert.pem" \
    -subj "/C=US/ST=State/L=City/O=WolfSSL Demo CA/CN=WolfSSL Demo Root CA"

echo "CA Certificate generated successfully"
echo ""

# ============================================
# Generate Server Certificate
# ============================================
echo "Generating Server Certificate..."

# Generate server private key
openssl genrsa -out "$CERTS_DIR/server-key.pem" 2048

# Generate server certificate signing request
openssl req -new -key "$CERTS_DIR/server-key.pem" \
    -out "$CERTS_DIR/server-csr.pem" \
    -subj "/C=US/ST=State/L=City/O=WolfSSL Demo/CN=server"

# Create server certificate extensions
cat > "$CERTS_DIR/server-ext.cnf" << EOF
subjectAltName = DNS:server,DNS:localhost,IP:127.0.0.1
extendedKeyUsage = serverAuth
EOF

# Sign server certificate with CA
openssl x509 -req -in "$CERTS_DIR/server-csr.pem" \
    -CA "$CERTS_DIR/ca-cert.pem" \
    -CAkey "$CERTS_DIR/ca-key.pem" \
    -CAcreateserial \
    -out "$CERTS_DIR/server-cert.pem" \
    -days 365 \
    -extfile "$CERTS_DIR/server-ext.cnf"

echo "Server Certificate generated successfully"
echo ""

# ============================================
# Generate Client Certificate
# ============================================
echo "Generating Client Certificate..."

# Generate client private key
openssl genrsa -out "$CERTS_DIR/client-key.pem" 2048

# Generate client certificate signing request
openssl req -new -key "$CERTS_DIR/client-key.pem" \
    -out "$CERTS_DIR/client-csr.pem" \
    -subj "/C=US/ST=State/L=City/O=WolfSSL Demo/CN=client"

# Create client certificate extensions
cat > "$CERTS_DIR/client-ext.cnf" << EOF
extendedKeyUsage = clientAuth
EOF

# Sign client certificate with CA
openssl x509 -req -in "$CERTS_DIR/client-csr.pem" \
    -CA "$CERTS_DIR/ca-cert.pem" \
    -CAkey "$CERTS_DIR/ca-key.pem" \
    -CAcreateserial \
    -out "$CERTS_DIR/client-cert.pem" \
    -days 365 \
    -extfile "$CERTS_DIR/client-ext.cnf"

echo "Client Certificate generated successfully"
echo ""

# Set permissions
chmod 644 "$CERTS_DIR"/*.pem
chmod 600 "$CERTS_DIR"/*-key.pem

# Clean up temporary files
rm -f "$CERTS_DIR"/*.csr "$CERTS_DIR"/*.cnf "$CERTS_DIR"/*.srl

echo "========================================="
echo "Certificate Generation Complete!"
echo "========================================="
echo ""
echo "Generated files:"
ls -lh "$CERTS_DIR"/*.pem
echo ""
echo "CA Certificate Info:"
openssl x509 -in "$CERTS_DIR/ca-cert.pem" -noout -subject -dates
echo ""
echo "Server Certificate Info:"
openssl x509 -in "$CERTS_DIR/server-cert.pem" -noout -subject -dates
echo ""
echo "Client Certificate Info:"
openssl x509 -in "$CERTS_DIR/client-cert.pem" -noout -subject -dates
