#!/bin/sh
# 门禁远程控制（Ubuntu 上位机侧）
# 用法：
#   ./doorctl.sh 1002      用工号开门
#   ./doorctl.sh close     关门
#   ./doorctl.sh pull      拉取历史记录
#   ./doorctl.sh hb        心跳测试
HOST=192.168.3.192
PORT=8888

case "$1" in
    ""|hb|heartbeat) PAYLOAD='{"cmd":"heartbeat"}' ;;
    pull|ls)         PAYLOAD='{"cmd":"pull"}' ;;
    close)           PAYLOAD='{"cmd":"close"}' ;;
    *)               PAYLOAD="{\"id\":\"$1\"}" ;;
esac

printf '%s\n' "$PAYLOAD" | nc -q 1 "$HOST" "$PORT"
