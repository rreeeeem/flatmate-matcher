FROM gcc:13
RUN apt-get update && apt-get install -y --no-install-recommends libssl-dev ca-certificates && rm -rf /var/lib/apt/lists/*
WORKDIR /app
COPY backend ./backend
COPY frontend ./frontend
COPY data/users.txt ./data/users.txt
RUN g++ -std=c++17 -pthread backend/server.cpp -o server -lssl -lcrypto
CMD ["./server"]