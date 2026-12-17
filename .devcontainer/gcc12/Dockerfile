FROM ubuntu:22.04

RUN apt-get update
RUN apt-get install -y cmake git g++-12

RUN update-alternatives --install /usr/bin/gcc gcc /usr/bin/gcc-12 100 \
    --slave   /usr/bin/g++ g++ /usr/bin/g++-12

ENV CC=gcc CXX=g++
