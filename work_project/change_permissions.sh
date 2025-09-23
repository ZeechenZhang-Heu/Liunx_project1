#!/bin/bash

# 定义目标目录
TARGET_DIR="./app"

# 获取当前用户名和组名
USER=book

# 更改权限
chmod -R 755 "$TARGET_DIR"

# 更改所属用户和组
chown -R "$USER":"$USER" "$TARGET_DIR"

echo "Permissions and ownership changed successfully."
