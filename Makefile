.PHONY: help build up down logs clean test verify-certs rebuild

help:
	@echo "WolfSSL POC - Available Commands"
	@echo "================================="
	@echo "make build         - Build all Docker containers"
	@echo "make up            - Start all services"
	@echo "make down          - Stop all services"
	@echo "make logs          - View logs from all containers"
	@echo "make test          - Run client tests"
	@echo "make clean         - Stop services and remove certificates"
	@echo "make rebuild       - Clean rebuild of everything"
	@echo "make verify-certs  - Verify certificate validity"

build:
	docker-compose build

up:
	docker-compose up -d
	@echo "Services started. View logs with: make logs"

down:
	docker-compose down

logs:
	docker-compose logs -f

test:
	docker exec -it wolfssl-client-c /app/wolfssl-client

clean:
	docker-compose down -v
	rm -rf certs/*
	@echo "All services stopped and certificates removed"

rebuild: clean
	docker-compose up --build

verify-certs:
	@echo "Verifying certificates..."
	@echo ""
	@echo "CA Certificate:"
	@openssl x509 -in certs/ca-cert.pem -noout -subject -dates 2>/dev/null || echo "CA cert not found"
	@echo ""
	@echo "Server Certificate:"
	@openssl x509 -in certs/server-cert.pem -noout -subject -dates 2>/dev/null || echo "Server cert not found"
	@openssl verify -CAfile certs/ca-cert.pem certs/server-cert.pem 2>/dev/null || echo "Verification failed"
	@echo ""
	@echo "Client Certificate:"
	@openssl x509 -in certs/client-cert.pem -noout -subject -dates 2>/dev/null || echo "Client cert not found"
	@openssl verify -CAfile certs/ca-cert.pem certs/client-cert.pem 2>/dev/null || echo "Verification failed"
