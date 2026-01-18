# Troubleshooting Guide for WolfSSL POC

## Common Issues and Solutions

### Error Code 139 (Segmentation Fault)

**Problem**: Container exits with code 139.

**Cause**: This was caused by incompatibility between Python wolfssl package and WolfSSL library versions.

**Solution**: The POC has been updated to use native C implementation instead of Python wrappers, which provides better stability and compatibility.

If you still encounter this:

1. Ensure you're using the latest version of the POC
2. Rebuild containers from scratch: `docker-compose down -v && docker-compose up --build`

---

### Certificates Not Generated

**Problem**: Server or client fails with "certificate not found" errors.

**Solution**:

```bash
# Check if certificates exist
ls -lh certs/

# If missing, manually run CA container
docker-compose run ca /ca/generate-certs.sh

# Verify certificates were created
ls -lh certs/
```

---

### Server Won't Start

**Problem**: Server container exits immediately or won't start.

**Diagnosis**:

```bash
# Check server logs
docker-compose logs server

# Look for specific errors
docker-compose logs server | grep ERROR
```

**Common Causes**:

1. **Port already in use**: Change port in docker-compose.yml
2. **Missing certificates**: Run CA container first
3. **Build failure**: Check build logs

**Solutions**:

```bash
# Rebuild server
docker-compose build server

# Start with verbose logging
docker-compose up server
```

---

### Client Cannot Connect

**Problem**: Client shows "connection refused" or timeout errors.

**Diagnosis**:

```bash
# Check if server is running
docker-compose ps

# Test network connectivity
docker exec -it wolfssl-client ping server

# Check if port is accessible
docker exec -it wolfssl-client nc -zv server 8443
```

**Solutions**:

1. Ensure server is running: `docker-compose ps`
2. Verify network: `docker network ls`
3. Check firewall rules if testing from host

---

### SSL Handshake Failures

**Problem**: Connection established but SSL handshake fails.

**Common Errors**:

- "peer did not return a certificate"
- "unable to verify the first certificate"
- "certificate verify failed"

**Solutions**:

1. **Verify certificates are valid**:

```bash
# Check CA cert
openssl x509 -in certs/ca-cert.pem -text -noout

# Verify certificate chain
openssl verify -CAfile certs/ca-cert.pem certs/server-cert.pem
openssl verify -CAfile certs/ca-cert.pem certs/client-cert.pem
```

2. **Regenerate certificates**:

```bash
# Remove old certificates
docker-compose down
rm -rf certs/*

# Generate fresh certificates
docker-compose up --build
```

3. **Check certificate permissions**:

```bash
# Certificates should be readable
ls -l certs/
# Keys should be restrictive (600)
```

---

### Port Conflict (Port 8443 in use)

**Problem**: "bind: address already in use"

**Solution**: Change the host port in docker-compose.yml:

```yaml
ports:
  - "9443:8443" # Use port 9443 on host instead
```

Then access via: `https://localhost:9443`

---

### Docker Build Failures

**Problem**: WolfSSL compilation fails during Docker build.

**Solutions**:

1. **Check internet connectivity** (needed to clone WolfSSL):

```bash
ping github.com
```

2. **Increase Docker resources**:
   - Docker Desktop: Settings → Resources → Increase CPU/Memory
   - Linux: Check available resources

3. **Clean rebuild**:

```bash
docker-compose down
docker system prune -a  # Warning: removes all unused images
docker-compose build --no-cache
```

---

### Container Keeps Restarting

**Problem**: Container repeatedly restarts.

**Diagnosis**:

```bash
# Check restart count
docker-compose ps

# View logs for crash details
docker-compose logs --tail=50 server
```

**Solutions**:

1. Check for port conflicts
2. Verify certificate files exist and are readable
3. Review application logs for errors

---

### Testing from Host Machine Fails

**Problem**: curl from host fails to connect.

**Solutions**:

1. **Verify port mapping**:

```bash
docker-compose ps
# Should show 0.0.0.0:8443->8443/tcp
```

2. **Test with proper certificates**:

```bash
# Correct curl command
curl --cacert certs/ca-cert.pem \
     --cert certs/client-cert.pem \
     --key certs/client-key.pem \
     https://localhost:8443/

# Add -v for verbose output
curl -v --cacert certs/ca-cert.pem \
        --cert certs/client-cert.pem \
        --key certs/client-key.pem \
        https://localhost:8443/
```

3. **Check if server is listening**:

```bash
# From host
netstat -an | grep 8443

# Or
lsof -i :8443
```

---

### WolfSSL Library Not Found

**Problem**: "error while loading shared libraries: libwolfssl.so"

**Solution**: This should not happen in Docker containers. If it does:

```bash
# Rebuild with clean state
docker-compose build --no-cache

# Verify library is installed
docker run --rm wolfssl-server ldconfig -p | grep wolfssl
```

---

## Performance Issues

### Slow Build Times

**Solutions**:

1. Use Docker BuildKit: `DOCKER_BUILDKIT=1 docker-compose build`
2. Parallel builds: Already configured with `make -j$(nproc)`
3. Cache WolfSSL build in custom base image

### Slow Container Startup

**Normal**: First startup takes 5-10 seconds for certificate generation.

**If slower**:

1. Check system resources
2. Verify no competing processes
3. Review logs for warnings

---

## Advanced Debugging

### Enable WolfSSL Debug Logging

Edit Dockerfiles to add `--enable-debug` (already included):

```dockerfile
./configure \
    --enable-debug \
    --enable-opensslextra \
    ...
```

Then in source code, add:

```c
wolfSSL_Debugging_ON();  // Enable debug output
```

### Inspect SSL Connection Details

Add to client.c after handshake:

```c
// Get detailed cipher info
printf("Protocol: %s\n", wolfSSL_get_version(ssl));
printf("Cipher: %s\n", wolfSSL_get_cipher(ssl));
```

### Network Packet Capture

```bash
# Install tcpdump in container
docker exec -it wolfssl-server apt-get update && apt-get install -y tcpdump

# Capture traffic
docker exec -it wolfssl-server tcpdump -i eth0 -w /tmp/capture.pcap port 8443

# Copy to host for analysis with Wireshark
docker cp wolfssl-server:/tmp/capture.pcap ./
```

---

## Getting Help

If you encounter issues not covered here:

1. **Check logs first**: `docker-compose logs`
2. **Verify setup**: Run through Quick Start from scratch
3. **Check WolfSSL documentation**: https://www.wolfssl.com/documentation/
4. **GitHub issues**: Search WolfSSL GitHub for similar problems

---

## Cleanup and Reset

**Complete reset** (use when all else fails):

```bash
# Stop and remove everything
docker-compose down -v

# Remove generated files
rm -rf certs/*

# Clean Docker system (careful!)
docker system prune -a

# Fresh start
docker-compose up --build
```

---

## Known Limitations

1. **No TLS 1.3** by default (can be enabled)
2. **Simple HTTP responses** (not a full web server)
3. **No certificate revocation** checking
4. **Self-signed certificates** (not for production)

---

Remember: This is a proof-of-concept for learning WolfSSL. For production use, additional hardening, monitoring, and certificate management would be required.
