#!/usr/bin/env python3
# -*- coding: utf-8 -*-
"""
Token 防重放演示脚本
用法：在 Ubuntu 上执行  python3 token_demo.py
依赖：与 doorctl.py 同目录（复用其 make_token / talk）
"""
import json
import socket
import sys
import time

import doorctl

HOST = "192.168.3.192"
PORT = 8888


def send_raw(msg_dict, tag):
    """把一条 JSON 报文原样发出去，返回板子应答"""
    text = json.dumps(msg_dict, ensure_ascii=False) + "\n"
    try:
        with socket.create_connection((HOST, PORT), timeout=3) as s:
            s.sendall(text.encode("utf-8"))
            raw = s.recv(512).decode("utf-8", "replace").strip()
    except OSError as e:
        print("  [%s] 连接失败: %s" % (tag, e))
        return "连接失败"
    return raw


def make_msg(wid, pwd, ts_offset=0, reuse=None):
    """生成一条带 Token 的开门报文；reuse 传入 (ts,nonce,sign) 可原样复用"""
    if reuse:
        ts, nonce, sign = reuse
    else:
        ts, nonce, sign = doorctl.make_token()
        ts = str(int(ts) + ts_offset)
        sign = "%08X" % doorctl.fnv1a32("%s%s%s" % (ts, nonce, doorctl.TOKEN_SECRET))
    return {"id": wid, "pwd": pwd, "ts": ts, "nonce": nonce, "sign": sign}


def line(n, title):
    print("\n" + "=" * 54)
    print(" 场景 %d：%s" % (n, title))
    print("=" * 54)


def main():
    print("Token 防重放演示  目标 %s:%d" % (HOST, PORT))

    # ---------- 场景 1：正常带 Token 开门 ----------
    line(1, "正常开门（时间戳、随机数、签名都合法）")
    msg = make_msg("1002", "123456")
    print("  报文: %s" % json.dumps(msg, ensure_ascii=False))
    print("  应答: %s   <- ack 0 表示受理" % send_raw(msg, "正常"))
    time.sleep(1)

    # ---------- 场景 2：原样重放同一条报文 ----------
    line(2, "抓包重放（同一条报文原样再发一次）")
    ts, nonce, sign = doorctl.make_token()
    token = (ts, nonce, sign)
    m1 = make_msg("1003", "123456", reuse=token)
    print("  第一次发送: %s" % json.dumps(m1, ensure_ascii=False))
    print("  应答: %s   <- ack 0 正常开门" % send_raw(m1, "一次"))
    time.sleep(1)
    print("\n  --- 攻击者把同一条报文再发一次 ---")
    m2 = make_msg("1003", "123456", reuse=token)
    print("  第二次发送: %s" % json.dumps(m2, ensure_ascii=False))
    print("  应答: %s   <- ack -6 判定重放，拒绝" % send_raw(m2, "重放"))

    # ---------- 场景 3：时间戳过期 ----------
    line(3, "时间戳过期（伪装 120 秒前的旧指令）")
    old = make_msg("1001", "123456", ts_offset=-120)
    print("  报文: %s" % json.dumps(old, ensure_ascii=False))
    print("  应答: %s   <- ack -5 超出 60 秒时间窗" % send_raw(old, "过期"))

    # ---------- 场景 4：完全不带 Token ----------
    line(4, "不带 Token 的裸指令")
    bare = {"id": "1001", "pwd": "123456"}
    print("  报文: %s" % json.dumps(bare, ensure_ascii=False))
    print("  应答: %s   <- ack -5 缺少 Token 字段" % send_raw(bare, "裸指令"))

    print("\n" + "=" * 54)
    print(" 演示结束：0=受理  -5=Token缺失或过期  -6=签名错或重放")
    print("=" * 54)


if __name__ == "__main__":
    main()
