FROM --platform=linux/amd64 ubuntu
RUN apt update && apt install -y \
    nasm \
    build-essential \
    cmake
WORKDIR /workFROM --platform=linux/amd64 ubuntu
RUN apt update && apt install -y nasm build-essential
WORKDIR /work
