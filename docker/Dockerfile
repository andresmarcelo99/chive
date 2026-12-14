# cHive en Linux para la demo con varios nodos (ver docker/compose.yml).
# Etapa 1: compila. Etapa 2: solo el ejecutable y las librerías de Qt.
FROM ubuntu:24.04 AS build
RUN apt-get update && apt-get install -y --no-install-recommends \
        build-essential git ca-certificates python3-pip qt6-base-dev \
    && pip3 install --break-system-packages "cmake>=4.3" \
    && rm -rf /var/lib/apt/lists/*
WORKDIR /src
COPY CMakeLists.txt ./
COPY main.cpp ./
COPY common ./common
COPY protocol ./protocol
COPY server ./server
COPY agent ./agent
COPY structures ./structures
ARG JOBS=2
RUN cmake -S . -B build -DCMAKE_BUILD_TYPE=Release && cmake --build build -j"${JOBS}"

FROM ubuntu:24.04
RUN apt-get update && apt-get install -y --no-install-recommends libqt6core6t64 libqt6network6t64 tzdata \
    && rm -rf /var/lib/apt/lists/*
COPY --from=build /src/build/chive /usr/local/bin/chive
# chive.conf, chive.log y blacklist.txt se crean aquí
WORKDIR /data
ENV TERM=xterm-256color LANG=C.UTF-8 TZ=America/Tegucigalpa
ENTRYPOINT ["chive"]
