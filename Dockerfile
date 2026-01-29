FROM ubuntu:22.04

# Install development tools
RUN apt-get update && apt-get install -y \
    clang \
    clang-format \
    make \
    curl \
    && rm -rf /var/lib/apt/lists/*

# Set working directory
WORKDIR /workspace

# Copy source files
COPY . /workspace/

# Default to bash shell
CMD ["/bin/bash"]