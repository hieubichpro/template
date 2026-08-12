#!/bin/bash

# --- Cấu hình thông tin VPS ---
VPS_USER="root"               # User VPS
VPS_IP="157.66.100.215"          # IP VPS
VPS_PORT="22"                 # Cổng SSH
VPS_PASS="tommyteo"  # Điền mật khẩu VPS của bạn vào đây

REMOTE_DIR="/root/template"   # Thư mục đích trên VPS
LOCAL_DIR="/home/tiamo/hack/template/"

# Kiểm tra an toàn biến REMOTE_DIR
if [ -z "$REMOTE_DIR" ] || [ "$REMOTE_DIR" = "/" ]; then
    echo "==> Lỗi: REMOTE_DIR chưa được cấu hình đúng!"
    exit 1
fi

echo "==> Đang xóa thư mục cũ trên VPS ($REMOTE_DIR)..."
sshpass -p "$VPS_PASS" ssh -o StrictHostKeyChecking=no -p "$VPS_PORT" "$VPS_USER@$VPS_IP" "rm -rf $REMOTE_DIR"

echo "==> Đang đồng bộ thư mục mới lên VPS..."
rsync -avz -e "sshpass -p '$VPS_PASS' ssh -p $VPS_PORT -o StrictHostKeyChecking=no" --exclude='.git' "$LOCAL_DIR" "$VPS_USER@$VPS_IP:$REMOTE_DIR"

if [ $? -eq 0 ]; then
    echo "==> Đồng bộ thành công! Đang chạy auto.sh trên VPS..."
    sshpass -p "$VPS_PASS" ssh -o StrictHostKeyChecking=no -t -p "$VPS_PORT" "$VPS_USER@$VPS_IP" "cd $REMOTE_DIR && bash auto.sh"
else
    echo "==> Đồng bộ thất bại!"
    exit 1
fi