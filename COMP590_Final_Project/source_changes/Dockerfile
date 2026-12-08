FROM debian:trixie

RUN apt-get update && apt-get install -y \
    cmake \
    g++ \
    pkg-config \
    libx11-dev \
    libxext-dev \
    qt6-base-dev \
    qt6-svg-dev \
    libhunspell-dev \
    qt6-base-dev-tools \
    xvfb \
    && rm -rf /var/lib/apt/lists/*

WORKDIR /app

COPY . .

RUN cmake -S . -B build

RUN cmake --build build -j2

CMD ["bash", "-c", "xvfb-run -a timeout 10s ./build/featherpad/featherpad; code=$?; if [ $code -eq 124 ]; then echo PASS; exit 0; else echo FAIL; exit 1; fi"]
