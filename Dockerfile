FROM debian:bookworm-slim AS build
RUN apt-get update && apt-get install -y --no-install-recommends ca-certificates cmake g++ make libcurl4-openssl-dev nlohmann-json3-dev python3 python3-venv python3-pip && rm -rf /var/lib/apt/lists/*
WORKDIR /app
COPY CMakeLists.txt ./
COPY include ./include
COPY src ./src
COPY bridge.py requirements.txt ./
RUN cmake -S . -B build -DCMAKE_BUILD_TYPE=Release && cmake --build build --parallel
RUN python3 -m venv /opt/venv && /opt/venv/bin/pip install --no-cache-dir -r requirements.txt && /opt/venv/bin/python -m py_compile bridge.py

FROM debian:bookworm-slim
RUN apt-get update && apt-get install -y --no-install-recommends ca-certificates libcurl4 python3 ffmpeg libstdc++6 libgcc-s1 && rm -rf /var/lib/apt/lists/*
WORKDIR /app
COPY --from=build /app/build/vyom-stream /usr/local/bin/vyom-stream
COPY --from=build /app/bridge.py /app/bridge.py
COPY --from=build /opt/venv /opt/venv
ENV PATH="/opt/venv/bin:${PATH}" PORT=8080 BRIDGE_PORT=8090
EXPOSE 8080
CMD ["sh", "-c", "python /app/bridge.py & exec /usr/local/bin/vyom-stream"]
