FROM alpine:3.18

# Install OpenSSL for certificate generation
RUN apk add --no-cache openssl bash

WORKDIR /ca

# Copy certificate generation script
COPY generate-certs.sh /ca/

RUN chmod +x /ca/generate-certs.sh

CMD ["/ca/generate-certs.sh"]
