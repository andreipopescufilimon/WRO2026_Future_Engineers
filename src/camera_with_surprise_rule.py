import sensor
import time
from machine import UART, LED


uart = UART(1, 19200)

# ================================================================
#      RT1062 CUBE DETECTION
#      CUBE CLOSE DETECTION ONLY BY DISTANCE TO BOTTOM
#      FULL IMAGE HEIGHT/WIDTH RATIO COLOR INVERSION
#      Updated for OpenMV 5.x drawing API and Blob attributes
# ================================================================

# ---------------- DEBUG OPTIONS ----------------
DEBUG = True

DEBUG_ROI = True
DEBUG_RAW = False
DEBUG_ACCEPTED = True
DEBUG_PRINT = True
DEBUG_CUBE_DISTANCE = True
DEBUG_HEIGHT_RATIO = True


# ================================================================
# Camera Setup
# ================================================================

sensor.reset()
sensor.set_pixformat(sensor.RGB565)
sensor.set_framesize(sensor.QVGA)

sensor.set_vflip(True)
sensor.set_hmirror(True)

sensor.skip_frames(time=3000)

rgb_gain_db = sensor.get_rgb_gain_db()
print(rgb_gain_db)

sensor.set_auto_whitebal(False, rgb_gain_db=(62.9, 60.2, 61.9))
sensor.set_auto_exposure(False, exposure_us=26000)
sensor.set_auto_gain(False, gain_db=20)

clock = time.clock()


# ================================================================
# LEDs
# ================================================================

red_led = LED("LED_RED")
green_led = LED("LED_GREEN")
blue_led = LED("LED_BLUE")


def leds_off():
    red_led.off()
    green_led.off()
    blue_led.off()


green_led.on()
red_led.on()
time.sleep_ms(300)
leds_off()
time.sleep_ms(300)


# ================================================================
# Thresholds
# ================================================================

red_threshold = [
    (17, 50, 25, 58, 6, 45)
]

green_threshold = [
    (21, 60, -43, -14, 5, 33)
]


# ================================================================
# ROIs
# ================================================================

img_h = sensor.height()
img_w = sensor.width()

cubes_roi = (0, int(img_h * 0.45), img_w, int(img_h * 0.30))

# Full image used only for height/width measurement.
full_roi = (0, 0, img_w, img_h)


# ================================================================
# Filters
# ================================================================

min_cube_size = 550
min_valid_cube_area = 550
min_cube_density = 0.1
min_cube_width = 6
min_cube_height = 6


# ================================================================
# Close Detection Using Only Cube Bottom Y
# ================================================================

CLOSE_BOTTOM_Y = 145  # 146

CLOSE_CONFIRM_FRAMES = 1
close_counter = 0


# ================================================================
# Cube Height/Width Ratio
# ================================================================

HEIGHT_RATIO_THRESHOLD = 1.20
TOP_FREE_MARGIN = 2


# ================================================================
# Cube PD Follow
# ================================================================

kp_cube = 0.60
kd_cube = 1.60
pid_last_error = 0.0
max_cube_derivative = 0.35


# ================================================================
# Helpers
# ================================================================

def send(msg):
    uart.write(msg)


def clamp(value, low, high):
    if value < low:
        return low
    if value > high:
        return high
    return value


def get_largest_blob(blobs):
    if not blobs:
        return None
    # OpenMV 5.x: Blob fields are attributes, not methods.
    return max(blobs, key=lambda b: b.area)


def draw_label(img, blob, color, text):
    img.draw_rectangle(blob.rect, color=color)
    img.draw_cross((blob.cx, blob.cy), color=color)
    img.draw_string(
        (blob.x, blob.y + blob.h - 10),
        text,
        color=color
    )


def valid_cube_blob(blob):
    if not blob:
        return False

    if blob.area < min_valid_cube_area:
        return False

    if blob.w < min_cube_width or blob.h < min_cube_height:
        return False

    if blob.density < min_cube_density:
        return False

    # Reject thin reflections or vertical artifacts.
    if blob.w > 0:
        ratio = blob.h / blob.w
        if ratio > 3.2:
            return False

    return True


def choose_best_cube(red_blobs, green_blobs):
    red_cube = get_largest_blob([b for b in red_blobs if valid_cube_blob(b)])
    green_cube = get_largest_blob([b for b in green_blobs if valid_cube_blob(b)])

    if red_cube and green_cube:
        # Area selects between visible cubes, not closeness.
        if red_cube.area > green_cube.area * 1.15:
            return "R", red_cube

        if green_cube.area > red_cube.area * 1.15:
            return "G", green_cube

        # If similar, the lower cube is usually closer.
        if red_cube.cy >= green_cube.cy:
            return "R", red_cube
        else:
            return "G", green_cube

    if red_cube:
        return "R", red_cube

    if green_cube:
        return "G", green_cube

    return None, None


def get_cube_distance_data(cube):
    cube_bottom = cube.y + cube.h
    distance_to_bottom = img_h - cube_bottom

    # Only bottom Y is used for CLOSE. No area/width score.
    raw_close = cube_bottom >= CLOSE_BOTTOM_Y

    return cube_bottom, distance_to_bottom, raw_close


def get_cube_color_command(img, cube, color_char):
    visible_color = "RED" if color_char == "R" else "GREEN"
    opposite_color = "GREEN" if color_char == "R" else "RED"

    threshold = red_threshold if color_char == "R" else green_threshold

    # Detect the complete cube using the full image.
    # Do not use the following ROI for height/width measurement.
    full_blobs = img.find_blobs(
        threshold,
        roi=full_roi,
        pixels_threshold=min_cube_size,
        area_threshold=min_cube_size,
        merge=True,
        margin=10
    )

    full_cube = None
    best_overlap = 0

    # Match the full image cube with the selected ROI cube.
    for b in full_blobs:
        if b.w < min_cube_width or b.h < min_cube_height:
            continue

        if b.density < min_cube_density:
            continue

        overlap_w = max(
            0,
            min(b.x + b.w, cube.x + cube.w) - max(b.x, cube.x)
        )

        overlap_h = max(
            0,
            min(b.y + b.h, cube.y + cube.h) - max(b.y, cube.y)
        )

        overlap = overlap_w * overlap_h

        if overlap > best_overlap:
            best_overlap = overlap
            full_cube = b

    # If full image detection fails, send visible color.
    if not full_cube:
        return visible_color, None, "NO MATCH", None

    # Height and width are measured from the full image blob.
    ratio = full_cube.h / float(full_cube.w)

    # If the cube touches the top of the image,
    # ignore the ratio and send visible color.
    if full_cube.y <= TOP_FREE_MARGIN:
        return visible_color, ratio, "TOP CLIPPED", full_cube

    # If the top is free and the ratio is under 1.20,
    # send the opposite color.
    if ratio < HEIGHT_RATIO_THRESHOLD:
        return opposite_color, ratio, "INVERTED", full_cube

    return visible_color, ratio, "NORMAL", full_cube


def draw_cube_distance_debug(img, cube, color, cube_bottom, distance_to_bottom, raw_close, confirmed_close):
    cx = cube.cx

    DIST_COLOR = (0, 255, 255)        # cyan
    TEXT_COLOR = (255, 0, 255)        # magenta
    CLOSE_LINE_COLOR = (255, 255, 0)  # yellow
    BOTTOM_COLOR = (0, 255, 0)        # green
    FAR_COLOR = (0, 120, 255)         # blue-ish

    # Close trigger line
    img.draw_line(
        (0, CLOSE_BOTTOM_Y, img_w, CLOSE_BOTTOM_Y),
        color=CLOSE_LINE_COLOR
    )
    img.draw_string(
        (2, CLOSE_BOTTOM_Y - 10),
        "CLOSE Y {}".format(CLOSE_BOTTOM_Y),
        color=CLOSE_LINE_COLOR
    )

    # Image bottom reference line
    img.draw_line(
        (0, img_h - 2, img_w, img_h - 2),
        color=BOTTOM_COLOR
    )
    img.draw_string(
        (2, img_h - 14),
        "BOTTOM",
        color=BOTTOM_COLOR
    )

    # Distance from cube bottom to image bottom
    img.draw_line(
        (cx, cube_bottom, cx, img_h - 2),
        color=DIST_COLOR
    )

    # Cube bottom marker
    img.draw_circle((cx, cube_bottom, 4), color=DIST_COLOR)
    img.draw_cross((cx, cube_bottom), color=DIST_COLOR)

    # Horizontal marker on cube bottom
    img.draw_line(
        (cx - 10, cube_bottom, cx + 10, cube_bottom),
        color=DIST_COLOR
    )

    # Distance label
    mid_y = cube_bottom + (distance_to_bottom // 2)

    label_x = cx + 6
    if label_x > img_w - 95:
        label_x = cx - 90

    img.draw_string(
        (label_x, max(0, mid_y - 6)),
        "dist {}".format(distance_to_bottom),
        color=DIST_COLOR
    )

    status = "CLOSE" if confirmed_close else "FOLLOW"
    raw_status = "RAW CLOSE" if raw_close else "RAW FAR"

    img.draw_string((2, 2), "BOTTOM DIST DEBUG", color=TEXT_COLOR)
    img.draw_string((2, 14), "cube_bottom: {}".format(cube_bottom), color=TEXT_COLOR)
    img.draw_string((2, 26), "dist_bottom: {}".format(distance_to_bottom), color=TEXT_COLOR)
    img.draw_string(
        (2, 38),
        raw_status,
        color=CLOSE_LINE_COLOR if raw_close else FAR_COLOR
    )
    img.draw_string((2, 50), status, color=color)

    img.draw_string(
        (cube.x, max(0, cube.y - 12)),
        "bottom {} dist {}".format(cube_bottom, distance_to_bottom),
        color=TEXT_COLOR
    )


def draw_cube_height_debug(img, full_cube, ratio, decision, command):
    TEXT_COLOR = (255, 255, 255)
    TOP_COLOR = (255, 0, 255)
    CUBE_COLOR = (0, 255, 255)

    command_color = (255, 0, 0) if command == "RED" else (0, 255, 0)

    # Top clipping reference line
    img.draw_line(
        (0, TOP_FREE_MARGIN, img_w - 1, TOP_FREE_MARGIN),
        color=TOP_COLOR
    )

    if full_cube:
        # Full image cube bounding box
        img.draw_rectangle(full_cube.rect, color=CUBE_COLOR)

        img.draw_string(
            (2, 65),
            "width:{} height:{}".format(full_cube.w, full_cube.h),
            color=TEXT_COLOR
        )

        img.draw_string(
            (2, 77),
            "top_y:{}".format(full_cube.y),
            color=TOP_COLOR
        )

        # Mark the full cube top edge
        img.draw_line(
            (
                full_cube.x,
                full_cube.y,
                full_cube.x + full_cube.w - 1,
                full_cube.y
            ),
            color=TOP_COLOR
        )

    ratio_text = "{:.2f}".format(ratio) if ratio is not None else "N/A"

    img.draw_string((2, 89), "ratio:{}".format(ratio_text), color=TEXT_COLOR)
    img.draw_string((2, 101), decision, color=TEXT_COLOR)
    img.draw_string((2, 113), "CLOSE CMD: {}".format(command), color=command_color)


# ================================================================
# Main Loop
# ================================================================

while True:
    clock.tick()
    img = sensor.snapshot()

    target_x = img_w // 2

    # ============================================================
    # Cube Detection
    # ============================================================

    red_raw = img.find_blobs(
        red_threshold,
        roi=cubes_roi,
        pixels_threshold=min_cube_size,
        area_threshold=min_cube_size,
        merge=True,
        margin=10
    )

    green_raw = img.find_blobs(
        green_threshold,
        roi=cubes_roi,
        pixels_threshold=min_cube_size,
        area_threshold=min_cube_size,
        merge=True,
        margin=10
    )

    red_blobs = [b for b in red_raw if valid_cube_blob(b)]
    green_blobs = [b for b in green_raw if valid_cube_blob(b)]

    # ============================================================
    # Cube PD Following
    # UART commands:
    # S+0.123 while following
    # RED / GREEN when close
    # ============================================================

    color_char, cube = choose_best_cube(red_blobs, green_blobs)

    if cube:
        if color_char == "R":
            draw_color = (255, 0, 0)
            label = "RED"
        else:
            draw_color = (0, 255, 0)
            label = "GREEN"

        # Steering uses center X only.
        error = (cube.cx - target_x) / float(target_x)

        derivative = error - pid_last_error
        derivative = clamp(derivative, -max_cube_derivative, max_cube_derivative)

        pid_output = kp_cube * error + kd_cube * derivative
        pid_last_error = error

        # Distance logic using ONLY cube bottom Y.
        cube_bottom, distance_to_bottom, raw_close = get_cube_distance_data(cube)

        if raw_close:
            close_counter += 1
        else:
            close_counter = 0

        confirmed_close = close_counter >= CLOSE_CONFIRM_FRAMES

        # ========================================================
        # Full Image Height/Width Measurement
        # ========================================================

        # Measure the full cube on every detected frame.
        # The following ROI is not used for this measurement.
        command, ratio, decision, full_cube = get_cube_color_command(
            img,
            cube,
            color_char
        )

        # ========================================================
        # Follow / Close Commands
        # ========================================================

        if not confirmed_close:
            send("S{:+.3f}\n".format(pid_output))

            if DEBUG and DEBUG_PRINT:
                print(
                    "{} FOLLOW err:{:+.3f} pid:{:+.3f} bottom:{} dist_to_bottom:{} close_count:{} ratio:{} decision:{}".format(
                        label,
                        error,
                        pid_output,
                        cube_bottom,
                        distance_to_bottom,
                        close_counter,
                        "{:.2f}".format(ratio) if ratio is not None else "N/A",
                        decision
                    )
                )

        else:
            # Send opposite color if ratio < 1.20 and top is free.
            # Send visible color if ratio >= 1.20 or top is clipped.
            send(command + "\n")

            if DEBUG and DEBUG_PRINT:
                print(
                    "{} CLOSE bottom:{} dist_to_bottom:{} ratio:{} decision:{} sent:{}".format(
                        label,
                        cube_bottom,
                        distance_to_bottom,
                        "{:.2f}".format(ratio) if ratio is not None else "N/A",
                        decision,
                        command
                    )
                )

        # ========================================================
        # Debug Accepted Cube
        # ========================================================

        if DEBUG and DEBUG_ACCEPTED:
            draw_label(img, cube, draw_color, label)

        if DEBUG and DEBUG_CUBE_DISTANCE:
            draw_cube_distance_debug(
                img,
                cube,
                draw_color,
                cube_bottom,
                distance_to_bottom,
                raw_close,
                confirmed_close
            )

        # Display full image ratio during FOLLOW and CLOSE.
        if DEBUG and DEBUG_HEIGHT_RATIO:
            draw_cube_height_debug(
                img,
                full_cube,
                ratio,
                decision,
                command
            )

    else:
        # Prevent steering jump when cube appears again.
        pid_last_error *= 0.75
        close_counter = 0

    # ============================================================
    # Debug ROI
    # ============================================================

    if DEBUG and DEBUG_ROI:
        img.draw_rectangle(cubes_roi, color=(0, 255, 0))
        img.draw_string(
            (cubes_roi[0] + 3, cubes_roi[1] + 3),
            "CUBES ROI",
            color=(0, 255, 0)
        )

    # ============================================================
    # Debug raw blobs
    # ============================================================

    if DEBUG and DEBUG_RAW:
        for b in red_raw:
            img.draw_rectangle(b.rect, color=(120, 0, 0))

        for b in green_raw:
            img.draw_rectangle(b.rect, color=(0, 120, 0))

    # ============================================================
    # General Debug Print
    # ============================================================

    if DEBUG and DEBUG_PRINT:
        print(
            "FPS:",
            clock.fps(),
            "red:",
            len(red_blobs),
            "green:",
            len(green_blobs),
            "cube:",
            color_char if cube else "NONE"
        )
