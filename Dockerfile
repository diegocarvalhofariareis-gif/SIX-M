# SixM Dockerfile - Multi-stage build for Windows (using Windows Server Core)
# Usage: docker build -t sixm:latest --target runtime .

# ============================================================================
# Stage 1: Base with vcpkg and dependencies
# ============================================================================
FROM mcr.microsoft.com/windows/servercore:ltsc2022 AS base

# Install Chocolatey
RUN powershell -Command \
    Set-ExecutionPolicy Bypass -Scope Process -Force; \
    [System.Net.ServicePointManager]::SecurityProtocol = [System.Net.ServicePointManager]::SecurityProtocol -bor 3072; \
    iex ((New-Object System.Net.WebClient).DownloadString('https://community.chocolatey.org/install.ps1'))

# Install required tools via Chocolatey
RUN choco install -y \
    cmake --version=3.27.7 \
    ninja --version=1.11.1 \
    git --version=2.43.0 \
    python3 --version=3.11.7 \
    nodejs-lts --version=20.10.0 \
    visualstudio2022buildtools --version=17.8.0 --package-parameters "--add Microsoft.VisualStudio.Workload.VCTools --includeRecommended" \
    --no-progress

# Set up environment
ENV VCPKG_ROOT=C:/vcpkg
ENV VCPKG_DEFAULT_TRIPLET=x64-windows
ENV PATH="${PATH};C:/Program Files/CMake/bin;C:/Program Files/Ninja;C:/vcpkg"

# ============================================================================
# Stage 2: vcpkg and dependencies
# ============================================================================
FROM base AS vcpkg

# Clone and bootstrap vcpkg
RUN git clone https://github.com/microsoft/vcpkg.git C:/vcpkg --depth 1 && \
    C:/vcpkg/bootstrap-vcpkg.bat -disableMetrics

# Install SixM dependencies
RUN C:/vcpkg/vcpkg.exe install \
    lua:x64-windows \
    openssl:x64-windows \
    enet:x64-windows \
    protobuf:x64-windows \
    rapidjson:x64-windows \
    spdlog:x64-windows \
    fmt:x64-windows \
    zlib:x64-windows \
    gtest:x64-windows \
    --recurse

# Integrate with Visual Studio
RUN C:/vcpkg/vcpkg.exe integrate install

# ============================================================================
# Stage 3: Build SixM
# ============================================================================
FROM vcpkg AS builder

WORKDIR /sixm

# Copy source
COPY . .

# Configure CMake
RUN cmake -B build -G "Ninja" \
    -DCMAKE_BUILD_TYPE=Release \
    -DSIXM_BUILD_CLIENT=ON \
    -DSIXM_BUILD_SERVER=ON \
    -DSIXM_BUILD_TOOLS=ON \
    -DSIXM_BUILD_TESTS=ON \
    -DCMAKE_TOOLCHAIN_FILE=C:/vcpkg/scripts/buildsystems/vcpkg.cmake

# Build
RUN cmake --build build --config Release --parallel

# Run tests
RUN ctest --test-dir build --output-on-failure -C Release

# ============================================================================
# Stage 4: Runtime (minimal)
# ============================================================================
FROM mcr.microsoft.com/windows/servercore:ltsc2022 AS runtime

# Install VC++ Redistributable
RUN powershell -Command \
    [System.Net.ServicePointManager]::SecurityProtocol = [System.Net.ServicePointManager]::SecurityProtocol -bor 3072; \
    Invoke-WebRequest -Uri "https://aka.ms/vs/17/release/vc_redist.x64.exe" -OutFile "vc_redist.exe"; \
    Start-Process -Wait -FilePath "vc_redist.exe" -ArgumentList "/install", "/quiet", "/norestart"; \
    Remove-Item "vc_redist.exe"

# Create app directory
WORKDIR /app

# Copy binaries from builder
COPY --from=builder /sixm/build/bin/Release/ ./bin/
COPY --from=builder /sixm/resources/ ./resources/
COPY --from=builder /sixm/server.cfg.example ./server.cfg
COPY --from=builder /sixm/client.cfg.example ./client.cfg

# Create required directories
RUN mkdir logs, cache, crashdumps, data

# Expose default ports
EXPOSE 30120 30121

# Default command
ENTRYPOINT ["./bin/sixm-server.exe"]
CMD ["+exec", "server.cfg"]

# ============================================================================
# Stage 5: Development (with tools)
# ============================================================================
FROM builder AS dev

# Install development tools
RUN choco install -y \
    clang-format \
    clang-tidy \
    stylua \
    luacheck \
    prettier \
    eslint \
    --no-progress

# Set up development environment
ENV SIXM_DEV=1
WORKDIR /sixm

CMD ["powershell"]