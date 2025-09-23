ROOT_PATH = /home/book/nfs/drivers_projects/work/app/
INCLUDE_PATH =  $(ROOT_PATH)/include
SRC_PATH     = 	$(ROOT_PATH)src/app_uart.c \
				$(ROOT_PATH)src/app_utils.c \
				$(ROOT_PATH)src/pool/pool.c \
				$(ROOT_PATH)src/app_camera.c \
			    $(ROOT_PATH)main.c
TARGET = project_work
CC 	   = $(CROSS_COMPILE)gcc
CFLAGS = -I$(INCLUDE_PATH) -std=gnu99 -pthread
# 生成所有目标
all: $(TARGET)

# 链接生成目标文件
$(TARGET): $(SRC_PATH)
	$(CC) $(CFLAGS) $(SRC_PATH) -o $(TARGET)

clean:
	rm -f $(TARGET)
