FROM gcc:13
WORKDIR /app
COPY backend ./backend
COPY frontend ./frontend
COPY data/users.txt ./data/users.txt
RUN g++ -std=c++17 -pthread backend/server.cpp -o server
CMD ["./server"]