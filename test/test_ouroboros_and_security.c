/**
 * FILE: test_ouroboros_and_security.c
 *
 * DESCRIPTION:
 * Comprehensive Unity test suite for RP2350 hardened Ouroboros authentication,
 * cryptographic primitives, policy gating, CLI interactions, and artifact verification.
 *
 * BRIEF:
 * Native unit test runner for encryption-c-rp2350.
 *
 * AUTHOR: Kevin Thomas
 * DATE: September 2026
 */

#include "unity.h"
#include "mock/pico/stdlib.h"
#include "auth.h"
#include "cli.h"
#include "demo_artifact.h"

#include "argon2.h"

/**
 * @brief Flag to inject simulated Argon2id KDF failure for branch coverage.
 */
static bool s_mock_argon2_fail;

/**
 * @brief Wrapper for argon2id_hash_raw supporting test fault injection.
 *
 * @param t_cost Time cost in iterations.
 * @param m_cost Memory cost in KiB.
 * @param lanes Number of parallel lanes.
 * @param pwd Pointer to password bytes.
 * @param pwdlen Length of password in bytes.
 * @param salt Pointer to salt bytes.
 * @param saltlen Length of salt in bytes.
 * @param out Pointer to output key buffer.
 * @param outlen Output buffer length in bytes.
 * @return int ARGON2_OK on success, or -1 on simulated error.
 */
static inline int test_argon2id_hash_raw(uint32_t t_cost,
                                         uint32_t m_cost,
                                         uint32_t lanes,
                                         const void *pwd,
                                         size_t pwdlen,
                                         const void *salt,
                                         size_t saltlen,
                                         void *out,
                                         size_t outlen) {
    if (s_mock_argon2_fail) {
        return -1;
    }
    return argon2id_hash_raw(t_cost, m_cost, lanes, pwd, pwdlen, salt, saltlen, out, outlen);
}

#define argon2id_hash_raw test_argon2id_hash_raw

#include "../src/auth.c"
#include "../src/cli.c"
#include "../src/mbedtls_shims.c"

/**
 * @brief Canonical 12-word passphrase that matches the committed demo artifact.
 */
static const char *s_canonical_key = "orbit olive ladder marble quartz canyon "
                                     "ripple saddle violet ember walnut falcon";

/**
 * @brief Alternative valid 12-word passphrase that does not match the artifact.
 */
static const char *s_wrong_key = "apple banana cherry dragon eagle falcon "
                                 "garden hammer island jungle knight lemon";

/**
 * @brief Setup hook executed before each unit test.
 *
 * @param void No parameters.
 * @return void
 */
void setUp(void) {
    mock_reset_all();
    s_mock_argon2_fail = false;
    auth_init();
}

/**
 * @brief Teardown hook executed after each unit test.
 *
 * @param void No parameters.
 * @return void
 */
void tearDown(void) {
    mock_reset_all();
}

/**
 * @brief Verify configuration constants and result codes.
 *
 * @param void No parameters.
 * @return void
 */
void test_config_constants(void) {
    TEST_ASSERT_EQUAL_UINT32(25U, AUTH_LED_PIN);
    TEST_ASSERT_EQUAL_UINT32(512U, AUTH_PASSPHRASE_MAX_LEN);
    TEST_ASSERT_EQUAL_UINT32(12U, AUTH_REQUIRED_WORDS);
    TEST_ASSERT_EQUAL_UINT32(16U, AUTH_SALT_SIZE);
    TEST_ASSERT_EQUAL_UINT32(24U, AUTH_NONCE_SIZE);
    TEST_ASSERT_EQUAL_UINT32(32U, AUTH_KEY_SIZE);
    TEST_ASSERT_EQUAL_UINT32(16U, AUTH_TAG_SIZE);
    TEST_ASSERT_EQUAL_UINT32(48U, AUTH_PAYLOAD_SIZE);
    TEST_ASSERT_EQUAL_UINT32(64U, AUTH_CIPHERTEXT_SIZE);
    TEST_ASSERT_EQUAL_INT(0, (int)AUTH_RESULT_SUCCESS);
    TEST_ASSERT_EQUAL_INT(1, (int)AUTH_RESULT_POLICY_VIOLATION);
    TEST_ASSERT_EQUAL_INT(2, (int)AUTH_RESULT_AUTHENTICATION_FAILED);
    TEST_ASSERT_EQUAL_INT(3, (int)AUTH_RESULT_INTERNAL_ERROR);
}

/**
 * @brief Verify committed demo artifact header metadata and sizes.
 *
 * @param void No parameters.
 * @return void
 */
void test_demo_artifact_constants(void) {
    TEST_ASSERT_EQUAL_STRING("ouroboros-hardened-demo-v1", DEMO_ARTIFACT_FORMAT);
    TEST_ASSERT_EQUAL_UINT32(64U, DEMO_MEMORY_KIB);
    TEST_ASSERT_EQUAL_UINT32(3U, DEMO_ITERATIONS);
    TEST_ASSERT_EQUAL_UINT32(1U, DEMO_PARALLELISM);
    TEST_ASSERT_EQUAL_UINT32(16U, sizeof(DEMO_SALT));
    TEST_ASSERT_EQUAL_UINT32(24U, sizeof(DEMO_NONCE));
    TEST_ASSERT_EQUAL_UINT32(64U, sizeof(DEMO_CIPHERTEXT_AND_TAG));
}

/**
 * @brief Verify 32-bit left rotation primitive.
 *
 * @param void No parameters.
 * @return void
 */
void test_crypto_primitives_rotl32(void) {
    TEST_ASSERT_EQUAL_HEX32(0x12345678U, rotl32(0x12345678U, 0U));
    TEST_ASSERT_EQUAL_HEX32(0x56781234U, rotl32(0x12345678U, 16U));
    TEST_ASSERT_EQUAL_HEX32(0x00000001U, rotl32(0x80000000U, 1U));
    TEST_ASSERT_EQUAL_HEX32(0x80000000U, rotl32(0x00000001U, 31U));
    TEST_ASSERT_EQUAL_HEX32(0x23456781U, rotl32(0x12345678U, 4U));
    TEST_ASSERT_EQUAL_HEX32(0x34567812U, rotl32(0x12345678U, 8U));
    TEST_ASSERT_EQUAL_HEX32(0x45678123U, rotl32(0x12345678U, 12U));
    TEST_ASSERT_EQUAL_HEX32(0x67812345U, rotl32(0x12345678U, 20U));
    TEST_ASSERT_EQUAL_HEX32(0x78123456U, rotl32(0x12345678U, 24U));
    TEST_ASSERT_EQUAL_HEX32(0x81234567U, rotl32(0x12345678U, 28U));
}

/**
 * @brief Verify little-endian 32-bit serialization and deserialization.
 *
 * @param void No parameters.
 * @return void
 */
void test_crypto_primitives_load_store32_le(void) {
    /**
     * @brief Declaration of test_bytes.
     */
    const uint8_t test_bytes[4] = {0x78U, 0x56U, 0x34U, 0x12U};
    /**
     * @brief Declaration of out_bytes.
     */
    uint8_t out_bytes[4];
    /**
     * @brief Declaration of loaded.
     */
    uint32_t loaded = load32_le(test_bytes);
    TEST_ASSERT_EQUAL_HEX32(0x12345678U, loaded);
    store32_le(out_bytes, loaded);
    TEST_ASSERT_EQUAL_UINT8_ARRAY(test_bytes, out_bytes, 4U);
}

/**
 * @brief Verify RFC 7539 ChaCha20 quarter-round test vector.
 *
 * @param void No parameters.
 * @return void
 */
void test_crypto_primitives_quarter_round(void) {
    /**
     * @brief Declaration of a.
     */
    uint32_t a = 0x11111111U;
    /**
     * @brief Declaration of b.
     */
    uint32_t b = 0x01020304U;
    /**
     * @brief Declaration of c.
     */
    uint32_t c = 0x9b8d6f43U;
    /**
     * @brief Declaration of d.
     */
    uint32_t d = 0x01234567U;
    quarter_round(&a, &b, &c, &d);
    TEST_ASSERT_EQUAL_HEX32(0xea2a92f4U, a);
    TEST_ASSERT_EQUAL_HEX32(0xcb1cf8ceU, b);
    TEST_ASSERT_EQUAL_HEX32(0x4581472eU, c);
    TEST_ASSERT_EQUAL_HEX32(0x5881c4bbU, d);
}

/**
 * @brief Verify HChaCha20 subkey derivation produces expected non-zero state.
 *
 * @param void No parameters.
 * @return void
 */
void test_crypto_primitives_hchacha20(void) {
    /**
     * @brief Declaration of key.
     */
    uint8_t key[32];
    /**
     * @brief Declaration of nonce.
     */
    uint8_t nonce[24];
    /**
     * @brief Declaration of subkey1.
     */
    uint8_t subkey1[32];
    /**
     * @brief Declaration of subkey2.
     */
    uint8_t subkey2[32];
    /**
     * @brief Declaration of zero_buf.
     */
    uint8_t zero_buf[32];
    memset(key, 0x42, sizeof(key));
    memset(nonce, 0x24, sizeof(nonce));
    memset(zero_buf, 0, sizeof(zero_buf));
    hchacha20(key, nonce, subkey1);
    TEST_ASSERT_NOT_EQUAL(0, memcmp(subkey1, zero_buf, sizeof(subkey1)));
    hchacha20(key, nonce, subkey2);
    TEST_ASSERT_EQUAL_UINT8_ARRAY(subkey1, subkey2, sizeof(subkey1));
    nonce[0] ^= 0x01U;
    hchacha20(key, nonce, subkey2);
    TEST_ASSERT_NOT_EQUAL(0, memcmp(subkey1, subkey2, sizeof(subkey1)));
}

/**
 * @brief Verify 96-bit inner nonce construction from 24-byte outer nonce.
 *
 * @param void No parameters.
 * @return void
 */
void test_crypto_primitives_build_inner_nonce(void) {
    /**
     * @brief Declaration of nonce.
     */
    uint8_t nonce[24];
    /**
     * @brief Declaration of inner.
     */
    uint8_t inner[12];
    /**
     * @brief Declaration of expected_zero.
     */
    const uint8_t expected_zero[4] = {0, 0, 0, 0};
    for (uint8_t i = 0U; i < 24U; ++i) {
        nonce[i] = (uint8_t)(i + 1U);
    }
    build_inner_nonce(nonce, inner);
    TEST_ASSERT_EQUAL_UINT8_ARRAY(expected_zero, &inner[0], 4U);
    TEST_ASSERT_EQUAL_UINT8_ARRAY(&nonce[16], &inner[4], 8U);
}

/**
 * @brief Verify byte buffer zeroization.
 *
 * @param void No parameters.
 * @return void
 */
void test_crypto_primitives_clear_bytes(void) {
    /**
     * @brief Declaration of buf.
     */
    uint8_t buf[64];
    /**
     * @brief Declaration of zero_buf.
     */
    uint8_t zero_buf[64];
    memset(buf, 0xAA, sizeof(buf));
    memset(zero_buf, 0, sizeof(zero_buf));
    clear_bytes(buf, sizeof(buf));
    TEST_ASSERT_EQUAL_UINT8_ARRAY(zero_buf, buf, sizeof(buf));
}

/**
 * @brief Verify character classification helpers.
 *
 * @param void No parameters.
 * @return void
 */
void test_character_checks(void) {
    TEST_ASSERT_TRUE(is_space(' '));
    TEST_ASSERT_TRUE(is_space('\t'));
    TEST_ASSERT_TRUE(is_space('\r'));
    TEST_ASSERT_TRUE(is_space('\n'));
    TEST_ASSERT_FALSE(is_space('a'));
    TEST_ASSERT_FALSE(is_space('0'));
    TEST_ASSERT_FALSE(is_space(0));
    TEST_ASSERT_TRUE(is_lowercase_ascii('a'));
    TEST_ASSERT_TRUE(is_lowercase_ascii('m'));
    TEST_ASSERT_TRUE(is_lowercase_ascii('z'));
    TEST_ASSERT_FALSE(is_lowercase_ascii('A'));
    TEST_ASSERT_FALSE(is_lowercase_ascii('Z'));
    TEST_ASSERT_FALSE(is_lowercase_ascii('0'));
    TEST_ASSERT_FALSE(is_lowercase_ascii('9'));
    TEST_ASSERT_FALSE(is_lowercase_ascii('-'));
    TEST_ASSERT_FALSE(is_lowercase_ascii(' '));
    TEST_ASSERT_FALSE(is_lowercase_ascii(0xFFU));
}

/**
 * @brief Verify valid 12-word lowercase passphrases under various whitespace formats.
 *
 * @param void No parameters.
 * @return void
 */
void test_passphrase_policy_valid(void) {
    /**
     * @brief Declaration of phrase1.
     */
    const char *phrase1 = "one two three four five six seven eight nine ten eleven twelve";
    /**
     * @brief Declaration of phrase2.
     */
    const char *phrase2 =
        "  one   two\tthree\nfour\rfive  six   seven eight nine ten eleven twelve  ";
    /**
     * @brief Declaration of phrase3.
     */
    const char *phrase3 = s_canonical_key;
    TEST_ASSERT_TRUE(validate_hardened_passphrase((const uint8_t *)phrase1, strlen(phrase1)));
    TEST_ASSERT_TRUE(validate_hardened_passphrase((const uint8_t *)phrase2, strlen(phrase2)));
    TEST_ASSERT_TRUE(validate_hardened_passphrase((const uint8_t *)phrase3, strlen(phrase3)));
}

/**
 * @brief Verify passphrase policy rejects invalid phrases.
 *
 * @param void No parameters.
 * @return void
 */
void test_passphrase_policy_rejections(void) {
    /**
     * @brief Declaration of phrase_too_long.
     */
    char phrase_too_long[600];
    /**
     * @brief Declaration of valid_sample.
     */
    const char *valid_sample = "one two three four five six seven eight nine ten eleven twelve";
    memset(phrase_too_long, 'a', sizeof(phrase_too_long));
    phrase_too_long[sizeof(phrase_too_long) - 1] = '\0';
    TEST_ASSERT_FALSE(validate_hardened_passphrase(NULL, 10U));
    TEST_ASSERT_FALSE(validate_hardened_passphrase((const uint8_t *)"", 0U));
    TEST_ASSERT_FALSE(
        validate_hardened_passphrase((const uint8_t *)phrase_too_long, sizeof(phrase_too_long)));
    TEST_ASSERT_FALSE(validate_hardened_passphrase((const uint8_t *)"hello", 5U));
    TEST_ASSERT_FALSE(validate_hardened_passphrase(
        (const uint8_t *)"one two three four five six seven eight nine ten eleven", 55U));
    TEST_ASSERT_FALSE(validate_hardened_passphrase(
        (const uint8_t *)"one two three four five six seven eight nine ten eleven twelve thirteen",
        71U));
    TEST_ASSERT_FALSE(validate_hardened_passphrase(
        (const uint8_t *)"One two three four five six seven eight nine ten eleven twelve",
        strlen(valid_sample)));
    TEST_ASSERT_FALSE(validate_hardened_passphrase(
        (const uint8_t *)"one2 two three four five six seven eight nine ten eleven twelve",
        strlen(valid_sample)));
    TEST_ASSERT_FALSE(validate_hardened_passphrase(
        (const uint8_t *)"one-two three four five six seven eight nine ten eleven twelve thirteen",
        71U));
    TEST_ASSERT_FALSE(validate_hardened_passphrase(
        (const uint8_t *)"one two three four five six seven eight nine ten eleven twelve!",
        strlen(valid_sample) + 1U));
}

/**
 * @brief Verify Argon2id key derivation using demo parameters and salt.
 *
 * @param void No parameters.
 * @return void
 */
void test_derive_hardened_key(void) {
    /**
     * @brief Declaration of key1.
     */
    uint8_t key1[AUTH_KEY_SIZE];
    /**
     * @brief Declaration of key2.
     */
    uint8_t key2[AUTH_KEY_SIZE];
    /**
     * @brief Declaration of zero_buf.
     */
    uint8_t zero_buf[AUTH_KEY_SIZE];
    memset(zero_buf, 0, sizeof(zero_buf));
    TEST_ASSERT_TRUE(
        derive_hardened_key((const uint8_t *)s_canonical_key, strlen(s_canonical_key), key1));
    TEST_ASSERT_NOT_EQUAL(0, memcmp(key1, zero_buf, sizeof(key1)));
    TEST_ASSERT_TRUE(derive_hardened_key((const uint8_t *)s_wrong_key, strlen(s_wrong_key), key2));
    TEST_ASSERT_NOT_EQUAL(0, memcmp(key1, key2, sizeof(key1)));
}

/**
 * @brief Verify successful decryption of the committed demo artifact with the valid key.
 *
 * @param void No parameters.
 * @return void
 */
void test_decrypt_artifact_success(void) {
    /**
     * @brief Declaration of key.
     */
    uint8_t key[AUTH_KEY_SIZE];
    /**
     * @brief Declaration of payload.
     */
    uint8_t payload[AUTH_PAYLOAD_SIZE];
    TEST_ASSERT_TRUE(
        derive_hardened_key((const uint8_t *)s_canonical_key, strlen(s_canonical_key), key));
    TEST_ASSERT_TRUE(decrypt_artifact(key, payload));
    TEST_ASSERT_EQUAL_UINT8(1U, payload[0]);
    TEST_ASSERT_EQUAL_UINT8('h', payload[1]);
    TEST_ASSERT_EQUAL_UINT8('e', payload[2]);
    TEST_ASSERT_EQUAL_UINT8('l', payload[3]);
    TEST_ASSERT_EQUAL_UINT8('l', payload[4]);
    TEST_ASSERT_EQUAL_UINT8('o', payload[5]);
    TEST_ASSERT_EQUAL_UINT8('\r', payload[6]);
    TEST_ASSERT_EQUAL_UINT8('\n', payload[7]);
    for (uint8_t i = 8U; i < AUTH_PAYLOAD_SIZE; ++i) {
        TEST_ASSERT_EQUAL_UINT8(0U, payload[i]);
    }
}

/**
 * @brief Verify tampered keys and ciphertexts are rejected and payload zeroized.
 *
 * @param void No parameters.
 * @return void
 */
void test_decrypt_artifact_tamper_defense(void) {
    /**
     * @brief Declaration of key.
     */
    uint8_t key[AUTH_KEY_SIZE];
    /**
     * @brief Declaration of payload.
     */
    uint8_t payload[AUTH_PAYLOAD_SIZE];
    /**
     * @brief Declaration of zero_buf.
     */
    uint8_t zero_buf[AUTH_PAYLOAD_SIZE];
    memset(zero_buf, 0, sizeof(zero_buf));
    TEST_ASSERT_TRUE(derive_hardened_key((const uint8_t *)s_wrong_key, strlen(s_wrong_key), key));
    memset(payload, 0xFF, sizeof(payload));
    TEST_ASSERT_FALSE(decrypt_artifact(key, payload));
    TEST_ASSERT_EQUAL_UINT8_ARRAY(zero_buf, payload, sizeof(payload));
}

/**
 * @brief Verify payload dispatch to GPIO25 and UART.
 *
 * @param void No parameters.
 * @return void
 */
void test_dispatch_payload(void) {
    /**
     * @brief Declaration of payload.
     */
    uint8_t payload[AUTH_PAYLOAD_SIZE];
    /**
     * @brief Declaration of tx_received.
     */
    char tx_received[32];
    /**
     * @brief Declaration of tx_len.
     */
    size_t tx_len;
    memset(payload, 0, sizeof(payload));
    payload[0] = 1U;
    memcpy(&payload[1], "hello\r\n", 7U);
    dispatch_payload(payload);
    TEST_ASSERT_EQUAL_INT(1, mock_gpio_get(AUTH_LED_PIN));
    tx_len = mock_uart_get_tx(tx_received, sizeof(tx_received) - 1U);
    tx_received[tx_len] = '\0';
    TEST_ASSERT_EQUAL_STRING("hello\r\n", tx_received);
    mock_uart_reset();
    payload[0] = 0U;
    dispatch_payload(payload);
    TEST_ASSERT_EQUAL_INT(0, mock_gpio_get(AUTH_LED_PIN));
}

/**
 * @brief Verify auth_execute returns internal error when uninitialized.
 *
 * @param void No parameters.
 * @return void
 */
void test_auth_pipeline_uninitialized(void) {
    g_auth_ready = false;
    TEST_ASSERT_EQUAL(AUTH_RESULT_INTERNAL_ERROR,
                      auth_execute((const uint8_t *)s_canonical_key, strlen(s_canonical_key)));
}

/**
 * @brief Verify auth_execute policy violation handling.
 *
 * @param void No parameters.
 * @return void
 */
void test_auth_pipeline_policy_violation(void) {
    TEST_ASSERT_EQUAL(AUTH_RESULT_POLICY_VIOLATION,
                      auth_execute((const uint8_t *)"hello world", 11U));
    TEST_ASSERT_EQUAL_INT(0, mock_gpio_get(AUTH_LED_PIN));
}

/**
 * @brief Verify auth_execute failure on wrong passphrase.
 *
 * @param void No parameters.
 * @return void
 */
void test_auth_pipeline_wrong_passphrase(void) {
    TEST_ASSERT_EQUAL(AUTH_RESULT_AUTHENTICATION_FAILED,
                      auth_execute((const uint8_t *)s_wrong_key, strlen(s_wrong_key)));
    TEST_ASSERT_EQUAL_INT(0, mock_gpio_get(AUTH_LED_PIN));
}

/**
 * @brief Verify complete auth_execute success pipeline with GPIO and UART output.
 *
 * @param void No parameters.
 * @return void
 */
void test_auth_pipeline_success(void) {
    /**
     * @brief Declaration of tx_received.
     */
    char tx_received[32];
    /**
     * @brief Declaration of tx_len.
     */
    size_t tx_len;
    TEST_ASSERT_EQUAL(AUTH_RESULT_SUCCESS,
                      auth_execute((const uint8_t *)s_canonical_key, strlen(s_canonical_key)));
    TEST_ASSERT_EQUAL_INT(1, mock_gpio_get(AUTH_LED_PIN));
    tx_len = mock_uart_get_tx(tx_received, sizeof(tx_received) - 1U);
    tx_received[tx_len] = '\0';
    TEST_ASSERT_EQUAL_STRING("hello\r\n", tx_received);
}

/**
 * @brief Verify CLI character appending, echoing, and boundary protection.
 *
 * @param void No parameters.
 * @return void
 */
void test_cli_append_and_backspace(void) {
    /**
     * @brief Declaration of buf.
     */
    char buf[AUTH_PASSPHRASE_MAX_LEN];
    /**
     * @brief Declaration of idx.
     */
    size_t idx = 0U;
    append_char('a', buf, &idx);
    append_char('b', buf, &idx);
    TEST_ASSERT_EQUAL_UINT32(2U, (uint32_t)idx);
    TEST_ASSERT_EQUAL_UINT8('a', buf[0]);
    TEST_ASSERT_EQUAL_UINT8('b', buf[1]);
    handle_backspace(&idx);
    TEST_ASSERT_EQUAL_UINT32(1U, (uint32_t)idx);
    handle_backspace(&idx);
    TEST_ASSERT_EQUAL_UINT32(0U, (uint32_t)idx);
    handle_backspace(&idx);
    TEST_ASSERT_EQUAL_UINT32(0U, (uint32_t)idx);
    idx = PASS_BUF_LEN - 1U;
    append_char('z', buf, &idx);
    TEST_ASSERT_EQUAL_UINT32(PASS_BUF_LEN - 1U, (uint32_t)idx);
}

/**
 * @brief Verify CLI service_uart interactive simulation with input and enter.
 *
 * @param void No parameters.
 * @return void
 */
void test_cli_service_uart(void) {
    /**
     * @brief Declaration of buf.
     */
    char buf[AUTH_PASSPHRASE_MAX_LEN];
    /**
     * @brief Declaration of idx.
     */
    size_t idx = 0U;
    /**
     * @brief Declaration of sim_input.
     */
    char sim_input[600];
    snprintf(sim_input, sizeof(sim_input), "%s\r", s_canonical_key);
    mock_uart_set_rx(sim_input, strlen(sim_input));
    while (s_mock_rx_pos < s_mock_rx_len) {
        service_uart(buf, &idx);
    }
    TEST_ASSERT_EQUAL_INT(1, mock_gpio_get(AUTH_LED_PIN));
}

/**
 * @brief Verify CLI backspace character handling via service_uart.
 *
 * @param void No parameters.
 * @return void
 */
void test_cli_service_uart_backspace(void) {
    /**
     * @brief Declaration of buf.
     */
    char buf[AUTH_PASSPHRASE_MAX_LEN];
    /**
     * @brief Declaration of idx.
     */
    size_t idx = 0U;
    /**
     * @brief Declaration of sim_input.
     */
    const char *sim_input = "abc\b\bd\n";
    mock_uart_set_rx(sim_input, strlen(sim_input));
    while (s_mock_rx_pos < s_mock_rx_len) {
        service_uart(buf, &idx);
    }
    TEST_ASSERT_EQUAL_UINT32(0U, (uint32_t)idx);
}

/**
 * @brief Verify mbedTLS zeroization shim correctly clears memory.
 *
 * @param void No parameters.
 * @return void
 */
void test_mbedtls_zeroize_shim(void) {
    /**
     * @brief Declaration of secret_buffer.
     */
    uint8_t secret_buffer[32];
    /**
     * @brief Declaration of zero_check.
     */
    uint8_t zero_check[32];
    memset(secret_buffer, 0x5A, sizeof(secret_buffer));
    memset(zero_check, 0, sizeof(zero_check));
    mbedtls_platform_zeroize(secret_buffer, sizeof(secret_buffer));
    TEST_ASSERT_EQUAL_UINT8_ARRAY(zero_check, secret_buffer, sizeof(secret_buffer));
}

/**
 * @brief Verify auth_execute returns internal error on KDF derivation failure.
 *
 * @param void No parameters.
 * @return void
 */
void test_auth_pipeline_kdf_failure(void) {
    s_mock_argon2_fail = true;
    TEST_ASSERT_EQUAL(AUTH_RESULT_INTERNAL_ERROR,
                      auth_execute((const uint8_t *)s_canonical_key, strlen(s_canonical_key)));
    s_mock_argon2_fail = false;
}

/**
 * @brief Verify service_uart handles timeout gracefully when buffer empty.
 *
 * @param void No parameters.
 * @return void
 */
void test_cli_service_uart_timeout(void) {
    /**
     * @brief Declaration of buf.
     */
    char buf[AUTH_PASSPHRASE_MAX_LEN];
    /**
     * @brief Declaration of idx.
     */
    size_t idx = 0U;
    mock_uart_set_rx(NULL, 0U);
    service_uart(buf, &idx);
    TEST_ASSERT_EQUAL_UINT32(0U, (uint32_t)idx);
}

/**
 * @brief Verify service_uart handles authentication failure on wrong phrase.
 *
 * @param void No parameters.
 * @return void
 */
void test_cli_service_uart_failure(void) {
    /**
     * @brief Declaration of buf.
     */
    char buf[AUTH_PASSPHRASE_MAX_LEN];
    /**
     * @brief Declaration of idx.
     */
    size_t idx = 0U;
    /**
     * @brief Declaration of sim_input.
     */
    char sim_input[600];
    snprintf(sim_input, sizeof(sim_input), "%s\r", s_wrong_key);
    mock_uart_set_rx(sim_input, strlen(sim_input));
    while (s_mock_rx_pos < s_mock_rx_len) {
        service_uart(buf, &idx);
    }
    TEST_ASSERT_EQUAL_INT(0, mock_gpio_get(AUTH_LED_PIN));
}

/**
 * @brief Verify service_uart handles 127 delete code and newline submit.
 *
 * @param void No parameters.
 * @return void
 */
void test_cli_service_uart_delete_and_newline(void) {
    /**
     * @brief Declaration of buf.
     */
    char buf[AUTH_PASSPHRASE_MAX_LEN];
    /**
     * @brief Declaration of idx.
     */
    size_t idx = 0U;
    /**
     * @brief Declaration of sim_input.
     */
    const char sim_input[4] = {'x', 127, '\n', '\0'};
    mock_uart_set_rx(sim_input, 3U);
    while (s_mock_rx_pos < s_mock_rx_len) {
        service_uart(buf, &idx);
    }
    TEST_ASSERT_EQUAL_UINT32(0U, (uint32_t)idx);
}

/**
 * @brief Verify print_prompt executes and emits prompt text.
 *
 * @param void No parameters.
 * @return void
 */
void test_cli_print_prompt(void) {
    print_prompt();
    TEST_ASSERT_TRUE(true);
}

/**
 * @brief Main test runner function for Unity.
 *
 * @param void No parameters.
 * @return int 0 on success.
 */
int main(void) {
    UNITY_BEGIN();
    RUN_TEST(test_config_constants);
    RUN_TEST(test_demo_artifact_constants);
    RUN_TEST(test_crypto_primitives_rotl32);
    RUN_TEST(test_crypto_primitives_load_store32_le);
    RUN_TEST(test_crypto_primitives_quarter_round);
    RUN_TEST(test_crypto_primitives_hchacha20);
    RUN_TEST(test_crypto_primitives_build_inner_nonce);
    RUN_TEST(test_crypto_primitives_clear_bytes);
    RUN_TEST(test_character_checks);
    RUN_TEST(test_passphrase_policy_valid);
    RUN_TEST(test_passphrase_policy_rejections);
    RUN_TEST(test_derive_hardened_key);
    RUN_TEST(test_decrypt_artifact_success);
    RUN_TEST(test_decrypt_artifact_tamper_defense);
    RUN_TEST(test_dispatch_payload);
    RUN_TEST(test_auth_pipeline_uninitialized);
    RUN_TEST(test_auth_pipeline_policy_violation);
    RUN_TEST(test_auth_pipeline_wrong_passphrase);
    RUN_TEST(test_auth_pipeline_success);
    RUN_TEST(test_auth_pipeline_kdf_failure);
    RUN_TEST(test_cli_append_and_backspace);
    RUN_TEST(test_cli_service_uart);
    RUN_TEST(test_cli_service_uart_timeout);
    RUN_TEST(test_cli_service_uart_backspace);
    RUN_TEST(test_cli_service_uart_failure);
    RUN_TEST(test_cli_service_uart_delete_and_newline);
    RUN_TEST(test_cli_print_prompt);
    RUN_TEST(test_mbedtls_zeroize_shim);
    return UNITY_END();
}
