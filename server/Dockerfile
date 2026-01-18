FROM ubuntu:22.04

ENV DEBIAN_FRONTEND=noninteractive

# Install dependencies
RUN apt-get update && apt-get install -y \
    build-essential \
    autoconf \
    libtool \
    git \
    wget \
    && rm -rf /var/lib/apt/lists/*

# Build and install WolfSSL
WORKDIR /tmp
RUN git clone --depth 1 --branch v5.6.6-stable https://github.com/wolfSSL/wolfssl.git && \
    cd wolfssl && \
    ./autogen.sh && \
    ./configure \
        --enable-opensslextra \
        --enable-opensslall \
        --enable-tlsv13 \
        --enable-alpn \
        --enable-sni \
        --enable-debug \
        --prefix=/usr/local && \
    make -j$(nproc) && \
    make install && \
    ldconfig && \
    cd .. && \
    rm -rf wolfssl

WORKDIR /app

# Copy server application
COPY server.c /app/
COPY Makefile /app/

# Build the server
RUN make

EXPOSE 8443

CMD ["./wolfssl-server"]
