import cv2
import numpy as np
import mediapipe as mp
import serial
import time
import random

# ================== 配置参数 ==================
SERIAL_PORT = 'COM11'          # 串口号（根据实际修改，若无需串口可设为None）
BAUDRATE = 115200
FRAME_SIZE = (640, 480)
MIN_DETECTION_CONFIDENCE = 0.7
MIN_TRACKING_CONFIDENCE = 0.5

NUM_POINTS = 5                 # 总分（需要触碰的次数）
SCORE_THRESHOLD = 40           # 手部中心与点的距离阈值（像素）
POINT_RADIUS = 15
UNSCORED_COLOR = (0, 0, 255)   # 红色
SCORED_COLOR = (0, 255, 0)     # 绿色
WIN_TEXT = "WIN!"
RESET_KEY = ord('r')           # R键重置游戏

INVALID_POS = 0xFFFF           # 无效坐标标志
SEND_INTERVAL = 3              # 每3帧发送一次

GAME_MODE_DURATION = 10        # 游戏模式持续时间（秒），可调整

# ================== 手势判断辅助函数 ==================
def is_finger_extended(landmarks, tip_idx, pip_idx, wrist_idx=0):
    """
    判断手指是否伸直（简化版：指尖到手腕距离 > 指根到手腕距离）
    """
    tip = landmarks[tip_idx]
    pip = landmarks[pip_idx]
    wrist = landmarks[wrist_idx]
    tip_dist = np.sqrt((tip.x - wrist.x)**2 + (tip.y - wrist.y)**2)
    pip_dist = np.sqrt((pip.x - wrist.x)**2 + (pip.y - wrist.y)**2)
    return tip_dist > pip_dist * 1.15

def recognize_gesture(hand_landmarks):
    """
    识别常见手势，返回手势名称字符串
    """
    lm = hand_landmarks.landmark

    # 手指伸直状态
    index_ext = is_finger_extended(lm, 8, 6)   # 食指
    middle_ext = is_finger_extended(lm, 12, 10) # 中指
    ring_ext = is_finger_extended(lm, 16, 14)   # 无名指
    pinky_ext = is_finger_extended(lm, 20, 18)  # 小指
    thumb_ext = is_finger_extended(lm, 4, 2)    # 拇指

    # 比耶：食指和中指伸直，其他手指弯曲
    if index_ext and middle_ext and not ring_ext and not pinky_ext:
        return "Victory"

    # 比心：拇指和食指指尖距离很近，且其他手指弯曲
    thumb_tip = lm[4]
    index_tip = lm[8]
    dist_thumb_index = np.sqrt((thumb_tip.x - index_tip.x)**2 +
                               (thumb_tip.y - index_tip.y)**2)
    if dist_thumb_index < 0.05 and not middle_ext and not ring_ext and not pinky_ext:
        return "Heart"

    # 手掌张开：所有手指伸直
    if index_ext and middle_ext and ring_ext and pinky_ext and thumb_ext:
        return "Open Palm"

    # 拳头：所有手指弯曲
    if not index_ext and not middle_ext and not ring_ext and not pinky_ext and not thumb_ext:
        return "Fist"

    # OK手势：拇指和食指指尖接近，其余手指伸直
    if dist_thumb_index < 0.05 and middle_ext and ring_ext and pinky_ext:
        return "OK"

    return "Unknown"

def get_hand_center(hand_landmarks):
    """
    获取手部中心坐标（使用中指根部 landmark 9）
    返回归一化坐标 (x, y)
    """
    lm = hand_landmarks.landmark
    return lm[9].x, lm[9].y

# ================== 串口连接函数 ==================
def connect_serial():
    global ser
    try:
        ser = serial.Serial(SERIAL_PORT, BAUDRATE, timeout=1, write_timeout=0.01)
        time.sleep(1)  # 等待串口稳定
        print(f"成功连接串口 {SERIAL_PORT}")
        return True
    except Exception as e:
        print(f"串口连接失败: {e}")
        ser = None
        return False

# ================== 初始化设备 ==================
cap = cv2.VideoCapture(0, cv2.CAP_DSHOW)
cap.set(cv2.CAP_PROP_FRAME_WIDTH, FRAME_SIZE[0])
cap.set(cv2.CAP_PROP_FRAME_HEIGHT, FRAME_SIZE[1])

mp_hands = mp.solutions.hands
hands = mp_hands.Hands(
    static_image_mode=False,
    max_num_hands=1,
    min_detection_confidence=MIN_DETECTION_CONFIDENCE,
    min_tracking_confidence=MIN_TRACKING_CONFIDENCE
)
mp_draw = mp.solutions.drawing_utils

ser = None
last_reconnect_time = time.time()
if SERIAL_PORT:
    connect_serial()

send_counter = 0

# ================== 游戏状态 ==================
score = 0
target_point = None
game_won = False
game_mode = False          # 游戏模式开关
prev_gesture = "Unknown"   # 上一帧手势
frozen_center = None       # 游戏模式下发送的冻结坐标
game_mode_start_time = 0   # 游戏模式开始时间

def generate_new_point():
    """生成一个随机点，限制在容易触及的区域"""
    global target_point
    x = random.randint(100, FRAME_SIZE[0] - 100)
    y = random.randint(FRAME_SIZE[1] // 3, FRAME_SIZE[1] - 100)
    target_point = (x, y)

def reset_game():
    """重置游戏状态"""
    global score, game_won
    score = 0
    game_won = False
    generate_new_point()
    print("游戏已重置，新点已生成")

# ================== 主循环 ==================
while cap.isOpened():
    ret, frame = cap.read()
    if not ret:
        print("视频流读取失败")
        continue

    frame = cv2.resize(frame, FRAME_SIZE)
    # 如需镜像可取消注释下一行
    # frame = cv2.flip(frame, 1)

    rgb_frame = cv2.cvtColor(frame, cv2.COLOR_BGR2RGB)
    results = hands.process(rgb_frame)

    hand_center = None
    gesture_name = "No Hand"

    if results.multi_hand_landmarks:
        for hand_landmarks in results.multi_hand_landmarks:
            # 绘制手部关键点和连接线
            mp_draw.draw_landmarks(frame, hand_landmarks, mp_hands.HAND_CONNECTIONS)
            gesture_name = recognize_gesture(hand_landmarks)

            # 手势切换逻辑：仅在非游戏模式下检测握拳进入游戏
            if not game_mode:
                if gesture_name == "Fist" and prev_gesture != "Fist":
                    game_mode = True
                    game_mode_start_time = time.time()
                    print("进入游戏模式，停止追踪")
                    reset_game()
                    # 记录冻结坐标：优先使用当前手部中心，否则屏幕中心
                    frozen_center = hand_center if hand_center is not None else (FRAME_SIZE[0]//2, FRAME_SIZE[1]//2)
            else:
                # 游戏模式下，检查倒计时是否结束
                if time.time() - game_mode_start_time > GAME_MODE_DURATION:
                    game_mode = False
                    print("游戏模式时间到，退出")
                    target_point = None
                    score = 0
                    game_won = False
                    frozen_center = None

            prev_gesture = gesture_name

            # 计算手部中心（像素坐标）
            norm_cx, norm_cy = get_hand_center(hand_landmarks)
            cx = int(norm_cx * FRAME_SIZE[0])
            cy = int(norm_cy * FRAME_SIZE[1])
            hand_center = (cx, cy)

            # 绘制手部中心点
            cv2.circle(frame, (cx, cy), 5, (255, 0, 0), -1)

            # 得分判断（仅在游戏模式且未胜利）
            if game_mode and not game_won and target_point is not None:
                px, py = target_point
                dist = np.sqrt((cx - px)**2 + (cy - py)**2)
                if dist < SCORE_THRESHOLD:
                    score += 1
                    print(f"得分！当前得分：{score}")
                    if score >= NUM_POINTS:
                        game_won = True
                        print("胜利！")
                        # 可选：胜利后自动退出游戏模式（这里保持显示，倒计时结束退出）
                    else:
                        generate_new_point()

    # 绘制目标点（仅在游戏模式且未胜利）
    if game_mode and target_point is not None:
        px, py = target_point
        # 胜利后点变绿，否则红色
        color = SCORED_COLOR if game_won else UNSCORED_COLOR
        cv2.circle(frame, (px, py), POINT_RADIUS, color, -1)
        cv2.circle(frame, (px, py), POINT_RADIUS, (255, 255, 255), 1)

    # 左上角信息显示（半透明背景）
    overlay = frame.copy()
    cv2.rectangle(overlay, (5, 5), (300, 120), (0, 0, 0), -1)
    cv2.addWeighted(overlay, 0.5, frame, 0.5, 0, frame)

    cv2.putText(frame, f"Score: {score}/{NUM_POINTS}", (10, 30),
                cv2.FONT_HERSHEY_SIMPLEX, 0.8, (255, 255, 0), 2)
    cv2.putText(frame, f"Gesture: {gesture_name}", (10, 60),
                cv2.FONT_HERSHEY_SIMPLEX, 0.8, (0, 255, 255), 2)
    mode_text = "Game" if game_mode else "Tracking"
    cv2.putText(frame, f"Mode: {mode_text}", (10, 90),
                cv2.FONT_HERSHEY_SIMPLEX, 0.8, (0, 255, 0), 2)

    if game_mode:
        remaining = max(0, int(GAME_MODE_DURATION - (time.time() - game_mode_start_time)))
        cv2.putText(frame, f"Time: {remaining}s", (10, 120),
                    cv2.FONT_HERSHEY_SIMPLEX, 0.8, (255, 0, 255), 2)

    if game_won:
        cv2.putText(frame, WIN_TEXT, (FRAME_SIZE[0]//2-100, FRAME_SIZE[1]//2),
                    cv2.FONT_HERSHEY_SIMPLEX, 2, (0, 255, 0), 4)

    # ---------- 串口自动重连与发送 ----------
    if SERIAL_PORT:
        if ser is None or not ser.is_open:
            current_time = time.time()
            if current_time - last_reconnect_time > 2:
                last_reconnect_time = current_time
                print("尝试重新连接串口...")
                connect_serial()
        else:
            send_counter += 1
            if send_counter >= SEND_INTERVAL:
                send_counter = 0
                if game_mode:
                    # 游戏模式：发送冻结坐标（舵机保持）
                    if frozen_center is not None:
                        cx, cy = frozen_center
                    else:
                        cx, cy = INVALID_POS, INVALID_POS
                else:
                    # 追踪模式：发送实时手部坐标
                    if hand_center is not None:
                        cx, cy = hand_center
                        if cx < 0 or cx >= FRAME_SIZE[0] or cy < 0 or cy >= FRAME_SIZE[1]:
                            cx, cy = INVALID_POS, INVALID_POS
                    else:
                        cx, cy = INVALID_POS, INVALID_POS

                try:
                    data = bytes([0xA3, 0xB3,
                                  cx & 0xFF, (cx >> 8) & 0xFF,
                                  cy & 0xFF, (cy >> 8) & 0xFF,
                                  0xC3])
                    ser.write(data)
                except Exception as e:
                    print(f"串口发送失败: {e}，将尝试重连")
                    ser.close()
                    ser = None

    cv2.imshow('Hand Gesture Game', frame)

    key = cv2.waitKey(1) & 0xFF
    if key == 27:          # ESC键退出
        break
    elif key == RESET_KEY: # R键重置游戏
        reset_game()
        # 如果正在游戏模式，也重置倒计时？建议按R只重置分数，不退出模式
        # 可自行修改

# 资源释放
cap.release()
cv2.destroyAllWindows()
if ser and ser.is_open:
    ser.close()
print("系统正常退出")