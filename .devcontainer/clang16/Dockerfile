FROM ubuntu:22.04

RUN apt-get update
RUN apt-get install -y cmake git clang-16 libc++-16-dev libc++abi-16-dev

RUN for f in /usr/lib/llvm-16/bin/*; do \
    update-alternatives --install /usr/bin/$(basename $f) $(basename $f) $f 100; \
    done

ENV CC=clang CXX=clang++
