"""Unit test adapter for VS Code Test Explorer."""
import subprocess
import sys
import unittest

_CACHED_OUTPUT = ""


def _get_unity_output() -> str:
    """
    Execute native tests and return stdout.

    Parameters
    ----------
    None

    Returns
    -------
    str
        Standard output from native test suite.
    """
    global _CACHED_OUTPUT
    if not _CACHED_OUTPUT:
        cmd = [sys.executable, "scripts/run_tests.py"]
        res = subprocess.run(cmd, capture_output=True, text=True)
        _CACHED_OUTPUT = res.stdout
    return _CACHED_OUTPUT


def _assert_unity_pass(test_name: str) -> None:
    """
    Assert that a named Unity test passed.

    Parameters
    ----------
    test_name : str
        Name of Unity test function.

    Returns
    -------
    None
    """
    output = _get_unity_output()
    expected = f":{test_name}:PASS"
    assert expected in output, f"{test_name} did not pass in Unity output"


class TestOuroborosFirmware(unittest.TestCase):
    """Test cases for RP2350 hardened Ouroboros firmware."""

    def test_01_config_constants(self) -> None:
        """
        Verify configuration constants.

        Parameters
        ----------
        None

        Returns
        -------
        None
        """
        _assert_unity_pass("test_config_constants")

    def test_02_demo_artifact_constants(self) -> None:
        """
        Verify demo artifact header constants.

        Parameters
        ----------
        None

        Returns
        -------
        None
        """
        _assert_unity_pass("test_demo_artifact_constants")

    def test_03_crypto_primitives_rotl32(self) -> None:
        """
        Verify rotl32 rotation primitive.

        Parameters
        ----------
        None

        Returns
        -------
        None
        """
        _assert_unity_pass("test_crypto_primitives_rotl32")

    def test_04_crypto_primitives_load_store32_le(self) -> None:
        """
        Verify 32-bit little-endian load and store.

        Parameters
        ----------
        None

        Returns
        -------
        None
        """
        _assert_unity_pass("test_crypto_primitives_load_store32_le")

    def test_05_crypto_primitives_quarter_round(self) -> None:
        """
        Verify ChaCha quarter-round primitive.

        Parameters
        ----------
        None

        Returns
        -------
        None
        """
        _assert_unity_pass("test_crypto_primitives_quarter_round")

    def test_06_crypto_primitives_hchacha20(self) -> None:
        """
        Verify HChaCha20 subkey derivation.

        Parameters
        ----------
        None

        Returns
        -------
        None
        """
        _assert_unity_pass("test_crypto_primitives_hchacha20")

    def test_07_crypto_primitives_build_inner_nonce(self) -> None:
        """
        Verify 96-bit inner nonce construction.

        Parameters
        ----------
        None

        Returns
        -------
        None
        """
        _assert_unity_pass("test_crypto_primitives_build_inner_nonce")

    def test_08_crypto_primitives_clear_bytes(self) -> None:
        """
        Verify memory buffer zeroization.

        Parameters
        ----------
        None

        Returns
        -------
        None
        """
        _assert_unity_pass("test_crypto_primitives_clear_bytes")

    def test_09_character_checks(self) -> None:
        """
        Verify character classification helpers.

        Parameters
        ----------
        None

        Returns
        -------
        None
        """
        _assert_unity_pass("test_character_checks")

    def test_10_passphrase_policy_valid(self) -> None:
        """
        Verify valid 12-word lowercase passphrases.

        Parameters
        ----------
        None

        Returns
        -------
        None
        """
        _assert_unity_pass("test_passphrase_policy_valid")

    def test_11_passphrase_policy_rejections(self) -> None:
        """
        Verify invalid passphrases are rejected.

        Parameters
        ----------
        None

        Returns
        -------
        None
        """
        _assert_unity_pass("test_passphrase_policy_rejections")

    def test_12_derive_hardened_key(self) -> None:
        """
        Verify Argon2id key derivation.

        Parameters
        ----------
        None

        Returns
        -------
        None
        """
        _assert_unity_pass("test_derive_hardened_key")

    def test_13_decrypt_artifact_success(self) -> None:
        """
        Verify successful artifact decryption.

        Parameters
        ----------
        None

        Returns
        -------
        None
        """
        _assert_unity_pass("test_decrypt_artifact_success")

    def test_14_decrypt_artifact_tamper_defense(self) -> None:
        """
        Verify tampering defense on decryption.

        Parameters
        ----------
        None

        Returns
        -------
        None
        """
        _assert_unity_pass("test_decrypt_artifact_tamper_defense")

    def test_15_dispatch_payload(self) -> None:
        """
        Verify payload dispatch to GPIO and UART.

        Parameters
        ----------
        None

        Returns
        -------
        None
        """
        _assert_unity_pass("test_dispatch_payload")

    def test_16_auth_pipeline_uninitialized(self) -> None:
        """
        Verify uninitialized authentication check.

        Parameters
        ----------
        None

        Returns
        -------
        None
        """
        _assert_unity_pass("test_auth_pipeline_uninitialized")

    def test_17_auth_pipeline_policy_violation(self) -> None:
        """
        Verify policy violation handling.

        Parameters
        ----------
        None

        Returns
        -------
        None
        """
        _assert_unity_pass("test_auth_pipeline_policy_violation")

    def test_18_auth_pipeline_wrong_passphrase(self) -> None:
        """
        Verify failure on wrong passphrase.

        Parameters
        ----------
        None

        Returns
        -------
        None
        """
        _assert_unity_pass("test_auth_pipeline_wrong_passphrase")

    def test_19_auth_pipeline_success(self) -> None:
        """
        Verify full authentication success pipeline.

        Parameters
        ----------
        None

        Returns
        -------
        None
        """
        _assert_unity_pass("test_auth_pipeline_success")

    def test_20_auth_pipeline_kdf_failure(self) -> None:
        """
        Verify KDF failure internal error handling.

        Parameters
        ----------
        None

        Returns
        -------
        None
        """
        _assert_unity_pass("test_auth_pipeline_kdf_failure")

    def test_21_cli_append_and_backspace(self) -> None:
        """
        Verify CLI character appending and backspace.

        Parameters
        ----------
        None

        Returns
        -------
        None
        """
        _assert_unity_pass("test_cli_append_and_backspace")

    def test_22_cli_service_uart(self) -> None:
        """
        Verify CLI service_uart interactive simulation.

        Parameters
        ----------
        None

        Returns
        -------
        None
        """
        _assert_unity_pass("test_cli_service_uart")

    def test_23_cli_service_uart_timeout(self) -> None:
        """
        Verify CLI service_uart timeout behavior.

        Parameters
        ----------
        None

        Returns
        -------
        None
        """
        _assert_unity_pass("test_cli_service_uart_timeout")

    def test_24_cli_service_uart_backspace(self) -> None:
        """
        Verify CLI backspace character processing.

        Parameters
        ----------
        None

        Returns
        -------
        None
        """
        _assert_unity_pass("test_cli_service_uart_backspace")

    def test_25_cli_service_uart_failure(self) -> None:
        """
        Verify CLI authentication failure on wrong input.

        Parameters
        ----------
        None

        Returns
        -------
        None
        """
        _assert_unity_pass("test_cli_service_uart_failure")

    def test_26_cli_service_uart_delete_and_newline(self) -> None:
        """
        Verify CLI 127 delete and newline handling.

        Parameters
        ----------
        None

        Returns
        -------
        None
        """
        _assert_unity_pass("test_cli_service_uart_delete_and_newline")

    def test_27_cli_print_prompt(self) -> None:
        """
        Verify prompt emission over UART.

        Parameters
        ----------
        None

        Returns
        -------
        None
        """
        _assert_unity_pass("test_cli_print_prompt")

    def test_28_mbedtls_zeroize_shim(self) -> None:
        """
        Verify mbedTLS zeroize shim clearing.

        Parameters
        ----------
        None

        Returns
        -------
        None
        """
        _assert_unity_pass("test_mbedtls_zeroize_shim")

    def test_29_audit_blank_lines(self) -> None:
        """
        Verify zero blank lines in C function bodies.

        Parameters
        ----------
        None

        Returns
        -------
        None
        """
        cmd = [sys.executable, "scripts/audit_blank_lines.py"]
        res = subprocess.run(cmd, capture_output=True, text=True)
        self.assertEqual(res.returncode, 0, res.stdout + res.stderr)

    def test_30_audit_python_standard(self) -> None:
        """
        Verify Python tooling standard compliance.

        Parameters
        ----------
        None

        Returns
        -------
        None
        """
        cmd = [sys.executable, "scripts/audit_python_standard.py"]
        res = subprocess.run(cmd, capture_output=True, text=True)
        self.assertEqual(res.returncode, 0, res.stdout + res.stderr)


if __name__ == "__main__":
    unittest.main()
