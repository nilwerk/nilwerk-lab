#include "hub_nvs_tokens.h"

#include <string.h>

#include "nvs.h"
#include "nvs_flash.h"

#define TOK_NAMESPACE "hub_tok"

esp_err_t hub_nvs_tokens_init(void)
{
    esp_err_t err = nvs_flash_init();
    if (err == ESP_ERR_NVS_NO_FREE_PAGES || err == ESP_ERR_NVS_NEW_VERSION_FOUND) {
        err = nvs_flash_erase();
        if (err == ESP_OK) err = nvs_flash_init();
    }
    return err;
}

static int tok_put(void *ctx, const char *hw_id, const char *token)
{
    (void)ctx;
    if (!hub_token_ok(token) || strlen(hw_id) != 15u) return -1;
    nvs_handle_t h;
    if (nvs_open(TOK_NAMESPACE, NVS_READWRITE, &h) != ESP_OK) return -1;
    esp_err_t err = nvs_set_str(h, hw_id, token);
    if (err == ESP_OK) err = nvs_commit(h);
    nvs_close(h);
    return err == ESP_OK ? 0 : -1;
}

static int tok_get(void *ctx, const char *hw_id, char *token_out, size_t cap)
{
    (void)ctx;
    if (!token_out || cap < HUB_TOKEN_BUF || strlen(hw_id) != 15u) return -1;
    nvs_handle_t h;
    if (nvs_open(TOK_NAMESPACE, NVS_READONLY, &h) != ESP_OK) return -1;
    size_t len = cap;
    esp_err_t err = nvs_get_str(h, hw_id, token_out, &len);
    nvs_close(h);
    return err == ESP_OK ? 0 : -1;
}

const hub_token_store_t hub_nvs_token_store = { tok_put, tok_get, NULL };
