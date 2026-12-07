#!/bin/bash
# 重新生成 LVGL 中文字库
# 用法：  ./gen_font.sh                    生成到 ui/zh_font.c（原文件自动备份为 .bak）
#         ./gen_font.sh /tmp/x/zh_font.c   生成到别处，不动原文件（先试效果用这个）
set -e
cd "$(dirname "$0")"

SRC_FONT=/home/wang/NotoSansSC-Regular.otf
OUT=${1:-ui/zh_font.c}
TMP_SYM=/tmp/_zh_symbols.txt

if [ ! -f "$SRC_FONT" ]; then
    echo "找不到源字体 $SRC_FONT"; exit 1
fi
if [ ! -f gb2312.txt ]; then
    echo "找不到 gb2312.txt，先跑 python3 make_gb2312.py"; exit 1
fi

# 合并 GB2312 汉字 + extra_chars.txt，去重后写入临时文件
# 用 Python 处理，避免 fold 按字节切断多字节汉字
python3 - <<'PY' > "$TMP_SYM"
import os

base = open('gb2312.txt', encoding='utf-8').read()
extra = ''
if os.path.exists('extra_chars.txt'):
    for line in open('extra_chars.txt', encoding='utf-8'):
        s = line.strip()
        if not s or s.startswith('#'):
            continue
        extra += s

seen, out = set(), []
for ch in base + extra:
    if ch.isspace() or ch in seen:
        continue
    seen.add(ch)
    out.append(ch)
print(''.join(out))
PY

SYMBOLS=$(cat "$TMP_SYM")
echo "基础汉字 $(python3 -c "print(len(open('gb2312.txt',encoding='utf-8').read().strip()))") 个"
echo "合并后总计 $(python3 -c "print(len(open('$TMP_SYM',encoding='utf-8').read().strip()))") 个字符"

# 调用 lv_font_conv，参数与原字库完全一致：24px、4bpp、ASCII 用 range、中文用 symbols
mkdir -p "$(dirname "$OUT")"
lv_font_conv \
    --font "$SRC_FONT" \
    --size 24 \
    --bpp 4 \
    --range 0x20-0x7E \
    --symbols "$SYMBOLS" \
    --format lvgl \
    --lv-include lvgl.h \
    -o "$OUT"

if [ "$OUT" = "ui/zh_font.c" ]; then
    cp -f "$OUT" "$OUT.bak"
fi
echo "生成完成：$(ls -lh "$OUT" | awk '{print $5, $9}')"
rm -f "$TMP_SYM"
