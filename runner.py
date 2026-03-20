import subprocess
import serial
import time
import re


# =========================
# 基本配置
# =========================

# 你的 decoder 可执行文件路径
DECODER_PATH = "decoder.exe"

# ESP32 所在串口
SERIAL_PORT = "COM4"

# 必须与 Arduino 里的 Serial.begin(115200) 一致
BAUDRATE = 115200

# 每帧显示间隔（秒）
FRAME_DELAY = 0.12


def get_text():
    """
    获取用户输入的原始文本。
    现在先手动输入，之后如果你改成网页/无线输入，
    只需要替换这个函数即可。
    """
    return input("Enter source text: ").strip()


def run_decoder(text):
    """
    调用 decoder.exe，并把输入文本送进去。
    返回：
        stdout: 标准输出
        stderr: 标准错误
        returncode: 返回码
    """
    result = subprocess.run(
        [DECODER_PATH],
        input=text + "\n",
        text=True,
        capture_output=True,
        encoding="utf-8",
        errors="replace"
    )
    return result.stdout, result.stderr, result.returncode


def extract_frames(stdout):
    """
    从 decoder.exe 的输出里提取真正要显示的帧。

    只匹配这种格式：
        [0/8] abcdef
        [1/8] abcdxx
        [2/8] hello

    返回：
        frames = ["abcdef", "abcdxx", "hello", ...]
    """
    frames = []

    # 解释：
    # ^\[(\d+)/(\d+)\]\s*(.*)$
    #   [数字/数字] 后面接实际显示内容
    pattern = re.compile(r'^\[(\d+)/(\d+)\]\s*(.*)$')

    for raw_line in stdout.splitlines():
        line = raw_line.strip()

        if not line:
            continue

        match = pattern.match(line)
        if match:
            frame_text = match.group(3)   # 只取真正显示的那部分
            frames.append(frame_text)

    return frames


def send_frames_to_esp32(frames):
    """
    将帧列表逐帧发送给 ESP32。

    注意：
    - 每一帧末尾都加 '\n'
    - 因为 Arduino 端当前程序是“收到一整行后显示”
    """
    ser = None
    try:
        ser = serial.Serial(SERIAL_PORT, BAUDRATE, timeout=1)

        # 串口打开后稍等一下，更稳
        time.sleep(2)

        print(f"Serial opened: {SERIAL_PORT} @ {BAUDRATE}")
        print(f"Sending {len(frames)} frames...")

        for i, frame in enumerate(frames):
            data = (frame + "\n").encode("utf-8")
            ser.write(data)

            print(f"Sent frame {i + 1}/{len(frames)}: {frame}")

            # 留一点时间，让 OLED 有“逐帧显示”的效果
            time.sleep(FRAME_DELAY)

        print("All frames sent.")

    finally:
        if ser is not None and ser.is_open:
            ser.close()
            print("Serial closed.")


def main():
    text = get_text()
    if not text:
        print("No text provided.")
        return

    stdout, stderr, code = run_decoder(text)

    print("=== Raw Decoder Output ===")
    print(stdout)

    if stderr:
        print("=== Decoder Error ===")
        print(stderr)

    print(f"Exit code: {code}")

    if code != 0:
        print("Decoder failed, stop sending.")
        return

    frames = extract_frames(stdout)

    print("=== Extracted Frames ===")
    for i, frame in enumerate(frames):
        print(f"{i}: {frame}")

    if not frames:
        print("No valid frames extracted.")
        return

    # 将提取出的帧发给 ESP32
    send_frames_to_esp32(frames)


if __name__ == "__main__":
    main()