FROM ubuntu:22.04

ENV DEBIAN_FRONTEND=noninteractive

# Install dependencies
RUN apt-get update && apt-get install -y \
    build-essential \
    autoconf \
    libtool \
    git \
    wget \
    curl \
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

# Copy client application
COPY client.c /app/
COPY Makefile /app/
COPY run-tests.sh /app/

# Build the client
RUN make

RUN chmod +x /app/run-tests.sh

CMD ["/app/run-tests.sh"]
