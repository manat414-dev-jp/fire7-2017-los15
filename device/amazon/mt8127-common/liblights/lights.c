/*
 * Copyright (C) 2016 The M.A.D. Team
 * Copyright (C) 2018 The LineageOS Project
 *
 * Licensed under the Apache License, Version 2.0 (the "License");
 * you may not use this file except in compliance with the License.
 * You may obtain a copy of the License at
 *
 *      http://www.apache.org/licenses/LICENSE-2.0
 *
 * Unless required by applicable law or agreed to in writing, software
 * distributed under the License is distributed on an "AS IS" BASIS,
 * WITHOUT WARRANTIES OR CONDITIONS OF ANY KIND, either express or implied.
 * See the License for the specific language governing permissions and
 * limitations under the License.
 */

#define LOG_TAG "lights"

#include <errno.h>
#include <fcntl.h>
#include <pthread.h>
#include <stdint.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <unistd.h>

#include <hardware/lights.h>
#include <log/log.h>

static pthread_once_t g_init = PTHREAD_ONCE_INIT;
static pthread_mutex_t g_lock = PTHREAD_MUTEX_INITIALIZER;
static struct light_state_t g_attention;
static struct light_state_t g_notification;
static struct light_state_t g_battery;

static char const* const RED_LED_FILE   = "/sys/class/leds/red/brightness";
static char const* const GREEN_LED_FILE = "/sys/class/leds/green/brightness";
static char const* const BLUE_LED_FILE  = "/sys/class/leds/blue/brightness";
static char const* const LCD_FILE       = "/sys/class/leds/lcd-backlight/brightness";
static char const* const BUTTONS_FILE   = "/sys/class/leds/button-backlight/brightness";

static void init_globals(void) {
    pthread_mutex_init(&g_lock, NULL);
}

static int write_int(char const* path, int value) {
    static int already_warned = 0;
    int fd = open(path, O_RDWR);
    if (fd >= 0) {
        char buffer[20];
        int bytes = snprintf(buffer, sizeof(buffer), "%d\n", value);
        ssize_t amt = write(fd, buffer, (size_t)bytes);
        close(fd);
        return amt == -1 ? -errno : 0;
    }
    if (!already_warned) {
        ALOGE("write_int failed to open %s (%s)\n", path, strerror(errno));
        already_warned = 1;
    }
    return -errno;
}

static int is_lit(struct light_state_t const* state) {
    return state->color & 0x00ffffff;
}

static int rgb_to_brightness(struct light_state_t const* state) {
    int color = state->color & 0x00ffffff;
    return ((77 * ((color >> 16) & 0x00ff)) +
            (150 * ((color >> 8) & 0x00ff)) +
            (29 * (color & 0x00ff))) >> 8;
}

static int set_light_backlight(struct light_device_t* dev,
        struct light_state_t const* state) {
    if (!dev) return -1;
    int brightness = rgb_to_brightness(state);
    pthread_mutex_lock(&g_lock);
    int err = write_int(LCD_FILE, brightness);
    pthread_mutex_unlock(&g_lock);
    return err;
}

static int set_light_buttons(struct light_device_t* dev,
        struct light_state_t const* state) {
    if (!dev) return -1;
    int on = is_lit(state);
    pthread_mutex_lock(&g_lock);
    int err = write_int(BUTTONS_FILE, on ? 255 : 0);
    pthread_mutex_unlock(&g_lock);
    return err;
}

static int set_speaker_light_locked(struct light_device_t* dev,
        struct light_state_t const* state) {
    if (!dev) return -1;
    int onMS = 0, offMS = 0;
    if (state->flashMode == LIGHT_FLASH_TIMED) {
        onMS = state->flashOnMS;
        offMS = state->flashOffMS;
    }
    unsigned int colorRGB = state->color;
    int red = (colorRGB >> 16) & 0xFF;
    int green = (colorRGB >> 8) & 0xFF;
    int blue = colorRGB & 0xFF;
    int val = (onMS > 0 && offMS > 0) ? 128 : 255;

    write_int(RED_LED_FILE, 0);
    write_int(GREEN_LED_FILE, 0);
    write_int(BLUE_LED_FILE, 0);
    if (red >= 128) write_int(RED_LED_FILE, val);
    if (green >= 128) write_int(GREEN_LED_FILE, val);
    if (blue >= 128) write_int(BLUE_LED_FILE, val);
    return 0;
}

static void handle_speaker_light_locked(struct light_device_t* dev) {
    if (is_lit(&g_attention)) {
        set_speaker_light_locked(dev, &g_attention);
    } else if (is_lit(&g_notification)) {
        set_speaker_light_locked(dev, &g_notification);
    } else {
        set_speaker_light_locked(dev, &g_battery);
    }
}

static int set_light_battery(struct light_device_t* dev,
        struct light_state_t const* state) {
    pthread_mutex_lock(&g_lock);
    g_battery = *state;
    handle_speaker_light_locked(dev);
    pthread_mutex_unlock(&g_lock);
    return 0;
}

static int set_light_notifications(struct light_device_t* dev,
        struct light_state_t const* state) {
    pthread_mutex_lock(&g_lock);
    g_notification = *state;
    handle_speaker_light_locked(dev);
    pthread_mutex_unlock(&g_lock);
    return 0;
}

static int set_light_attention(struct light_device_t* dev,
        struct light_state_t const* state) {
    pthread_mutex_lock(&g_lock);
    g_attention = *state;
    handle_speaker_light_locked(dev);
    pthread_mutex_unlock(&g_lock);
    return 0;
}

static int close_lights(struct light_device_t* dev) {
    free(dev);
    return 0;
}

static int open_lights(const struct hw_module_t* module, char const* name,
        struct hw_device_t** device) {
    int (*set_light)(struct light_device_t*, struct light_state_t const*);

    if (strcmp(LIGHT_ID_BACKLIGHT, name) == 0)
        set_light = set_light_backlight;
    else if (strcmp(LIGHT_ID_BUTTONS, name) == 0)
        set_light = set_light_buttons;
    else if (strcmp(LIGHT_ID_BATTERY, name) == 0)
        set_light = set_light_battery;
    else if (strcmp(LIGHT_ID_NOTIFICATIONS, name) == 0)
        set_light = set_light_notifications;
    else if (strcmp(LIGHT_ID_ATTENTION, name) == 0)
        set_light = set_light_attention;
    else
        return -EINVAL;

    pthread_once(&g_init, init_globals);

    struct light_device_t* dev = calloc(1, sizeof(struct light_device_t));
    if (!dev) return -ENOMEM;

    dev->common.tag = HARDWARE_DEVICE_TAG;
    dev->common.version = 0;
    dev->common.module = (struct hw_module_t*)module;
    dev->common.close = (int (*)(struct hw_device_t*))close_lights;
    dev->set_light = set_light;
    *device = (struct hw_device_t*)dev;
    return 0;
}

static struct hw_module_methods_t lights_module_methods = {
    .open = open_lights,
};

struct hw_module_t HAL_MODULE_INFO_SYM = {
    .tag = HARDWARE_MODULE_TAG,
    .version_major = 1,
    .version_minor = 0,
    .id = LIGHTS_HARDWARE_MODULE_ID,
    .name = "MT8127 Lights Module",
    .author = "LineageOS MT8127",
    .methods = &lights_module_methods,
};
