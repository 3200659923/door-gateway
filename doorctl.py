#!/usr/bin/env python3
# -*- coding: utf-8 -*-
"""
门禁远程控制（Ubuntu 上位机）
用法：
    ./doorctl.py 1002 123456 1     工号 密码 开门
    ./doorctl.py 1002 123456 0     关门（密码随便填）
    ./doorctl.py 1002 123456 9     查记录
    ./doorctl.py 1002 123456 8     心跳
    ./doorctl.py                   交互式，一步步提示
"""
import getpass
import json
import secrets
import socket
import sys
import time

HOST = "192.168.3.192"
PORT = 8888
TIMEOUT = 3.0
TOKEN_SECRET = "DOOR_SECRET_2026"

ACK_TEXT = {
    0: "成功",
    -1: "连接已满",
    -2: "工号未登记",
    -3: "密码错误",
    -4: "缺少密码",
    -5: "Token缺失或已过期",
    -6: "签名错误或指令重放",
}


def fnv1a32(s):
    """与 GEC 端 C 代码一致的 FNV-1a 32 位哈希"""
    h = 2166136261
    for b in s.encode("utf-8"):
        h ^= b
        h = (h * 16777619) & 0xFFFFFFFF
    return h


def make_token():
    """生成时间戳 + 随机数 + 签名三件套"""
    ts = int(time.time())
    nonce = secrets.token_hex(8)
    sign = fnv1a32("%d%s%s" % (ts, nonce, TOKEN_SECRET))
    return str(ts), nonce, "%08X" % sign


def talk(payload, read_all=False):
    """发一条指令，返回板子的原始应答"""
    text = json.dumps(payload, ensure_ascii=False) + "\n"
    with socket.create_connection((HOST, PORT), timeout=TIMEOUT) as s:
        s.sendall(text.encode("utf-8"))
        if read_all:
            s.settimeout(0.8)
            buf = b""
            while True:
                try:
                    chunk = s.recv(4096)
                except socket.timeout:
                    break
                if not chunk:
                    break
                buf += chunk
                if b'"end":1' in buf:
                    break
        else:
            buf = s.recv(4096)
    return buf.decode("utf-8", "replace").strip()


def do_open(wid, pwd):
    ts, nonce, sign = make_token()
    raw = talk({"id": wid, "pwd": pwd, "ts": ts,
                "nonce": nonce, "sign": sign})
    try:
        ack = json.loads(raw.splitlines()[0]).get("ack", 99)
    except Exception:
        ack = 99
    print("结果:", ACK_TEXT.get(ack, raw))


def do_close():
    talk({"cmd": "close"})
    print("结果: 已下发关门")


def do_pull():
    raw = talk({"cmd": "pull"}, read_all=True)
    lines = [x for x in raw.splitlines() if x and '"end":1' not in x]
    if not lines:
        print("暂无记录")
        return
    print("%-20s %-10s %-6s %s" % ("时间", "人员", "方式", "结果"))
    for x in lines:
        try:
            r = json.loads(x)
        except Exception:
            continue
        res = {0: "成功", 1: "拒绝", 2: "超时", 3: "尾随"}.get(r.get("result"), r.get("result"))
        print("%-20s %-10s %-6s %s" % (r.get("time"), r.get("user"),
                                       r.get("way"), res))


def do_hb():
    print("结果:", talk({"cmd": "heartbeat"}))


def run(wid, pwd, act):
    if act == "1":
        do_open(wid, pwd)
    elif act == "0":
        do_close()
    elif act == "9":
        do_pull()
    elif act == "8":
        do_hb()
    else:
        print("动作只能是 1 开门 / 0 关门 / 9 记录 / 8 心跳")


def main():
    if len(sys.argv) >= 4:
        run(sys.argv[1], sys.argv[2], sys.argv[3])
        return

    print("=" * 40)
    print(" 门禁远程控制   板子 %s:%d" % (HOST, PORT))
    print(" 动作：1=开门  0=关门  9=记录  8=心跳  q=退出")
    print("=" * 40)

    while True:
        wid = input("\n工号: ").strip()
        if wid.lower() in ("q", "quit", "exit", ""):
            break
        pwd = getpass.getpass("密码: ")
        act = input("动作 1开门 0关门 9记录 8心跳: ").strip() or "1"
        try:
            run(wid, pwd, act)
        except OSError as e:
            print("连接失败:", e)


if __name__ == "__main__":
    main()
