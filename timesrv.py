#!/usr/bin/env python3
# -*- coding: utf-8 -*-
"""极简时间服务：监听 TCP 8889，来一个连接就回一行 epoch 秒"""
import socket
import time

PORT = 8889

srv = socket.socket(socket.AF_INET, socket.SOCK_STREAM)
srv.setsockopt(socket.SOL_SOCKET, socket.SO_REUSEADDR, 1)
srv.bind(("0.0.0.0", PORT))
srv.listen(5)
print("time server on %d" % PORT, flush=True)

while True:
    try:
        conn, addr = srv.accept()
        conn.sendall(("%d\n" % int(time.time())).encode())
        conn.close()
    except Exception as e:
        print("err:", e, flush=True)
