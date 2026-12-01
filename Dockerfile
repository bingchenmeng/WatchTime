FROM ubuntu:24.04 AS build
RUN apt-get update && DEBIAN_FRONTEND=noninteractive apt-get install -y cmake g++ make pkg-config libjsoncpp-dev uuid-dev zlib1g-dev libssl-dev libsqlite3-dev libdrogon-dev
WORKDIR /src
COPY . .
RUN cmake -S . -B build && cmake --build build -j2

FROM ubuntu:24.04
RUN apt-get update && DEBIAN_FRONTEND=noninteractive apt-get install -y libdrogon1 libsqlite3-0 libjsoncpp25 libssl3 zlib1g && rm -rf /var/lib/apt/lists/*
WORKDIR /app
COPY --from=build /src/build/WatchTime /app/build/WatchTime
COPY --from=build /src/config.json /app/config.json
COPY --from=build /src/frontend/dist /app/frontend/dist
RUN mkdir -p /data
EXPOSE 5555
CMD ["sh", "-c", "sed -i \"s#\\\"filename\\\": \\\"watch_time.db\\\"#\\\"filename\\\": \\\"${WATCHTIME_DB_PATH:-/data/watch_time.db}\\\"#\" /app/config.json && /app/build/WatchTime"]
