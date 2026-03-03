/*
 * Base64 encoding/decoding (RFC1341)
 * Copyright (c) 2005, Jouni Malinen <j@w1.fi>
 *
 * This software may be distributed under the terms of the BSD license.
 * See README for more details.
 */

#ifndef BASE64_H
#define BASE64_H
/**
 * @brief Encodes a given data buffer into Base64 format.
 *
 * This function takes a source data buffer and encodes it into Base64 format. The Base64 encoding
 * process converts binary data into a text representation using a set of 64 characters, allowing
 * it to be transmitted or stored as text. The function returns a dynamically allocated buffer
 * containing the Base64-encoded data.
 *
 * @param src     Pointer to the source data buffer to be encoded.
 * @param len     Length of the source data buffer.
 * @param out_len Pointer to a variable that will hold the length of the resulting Base64-encoded data.
 *                Upon successful encoding, the variable will be updated with the actual output length.
 *
 * @return A dynamically allocated buffer containing the Base64-encoded data. The caller is responsible
 *         for freeing the memory allocated by this function.
 *
 * @note The caller is responsible for freeing the memory allocated by the returned buffer using the
 *       appropriate method (e.g., `free()` function).
 */
char *base64_encode(const void *src, size_t len, size_t *out_len);
/**
 * @brief Decodes a given Base64-encoded string into binary data.
 *
 * This function takes a Base64-encoded string and decodes it into its original binary representation.
 * The Base64 decoding process converts text data back into binary form, recovering the original data.
 * The function returns a dynamically allocated buffer containing the decoded binary data.
 *
 * @param src     Pointer to the Base64-encoded string to be decoded.
 * @param len     Length of the Base64-encoded string.
 * @param out_len Pointer to a variable that will hold the length of the resulting decoded binary data.
 *                Upon successful decoding, the variable will be updated with the actual output length.
 *
 * @return A dynamically allocated buffer containing the decoded binary data. The caller is responsible
 *         for freeing the memory allocated by this function.
 *
 * @note The caller is responsible for freeing the memory allocated by the returned buffer using the
 *       appropriate method (e.g., `free()` function).
 */
unsigned char *base64_decode(const char *src, size_t len, size_t *out_len);
/**
 * @brief Encodes a given data buffer into Base64 URL-safe format.
 *
 * This function takes a source data buffer and encodes it into Base64 URL-safe format. The Base64 URL-safe
 * encoding process converts binary data into a text representation using a set of URL-safe characters, suitable
 * for use in URLs or filenames. The function returns a dynamically allocated buffer containing the Base64
 * URL-safe encoded data.
 *
 * @param src     Pointer to the source data buffer to be encoded.
 * @param len     Length of the source data buffer.
 * @param out_len Pointer to a variable that will hold the length of the resulting Base64 URL-safe encoded data.
 *                Upon successful encoding, the variable will be updated with the actual output length.
 *
 * @return A dynamically allocated buffer containing the Base64 URL-safe encoded data. The caller is responsible
 *         for freeing the memory allocated by this function.
 *
 * @note The caller is responsible for freeing the memory allocated by the returned buffer using the appropriate
 *       method (e.g., `free()` function).
 */
char *base64_url_encode(const void *src, size_t len, size_t *out_len);
/**
 * @brief Decodes a given Base64 URL-safe encoded string into binary data.
 *
 * This function takes a Base64 URL-safe encoded string and decodes it into its original binary representation.
 * The Base64 URL-safe decoding process converts text data back into binary form, recovering the original data.
 * The function returns a dynamically allocated buffer containing the decoded binary data.
 *
 * @param src     Pointer to the Base64 URL-safe encoded string to be decoded.
 * @param len     Length of the Base64 URL-safe encoded string.
 * @param out_len Pointer to a variable that will hold the length of the resulting decoded binary data.
 *                Upon successful decoding, the variable will be updated with the actual output length.
 *
 * @return A dynamically allocated buffer containing the decoded binary data. The caller is responsible
 *         for freeing the memory allocated by this function.
 *
 * @note The caller is responsible for freeing the memory allocated by the returned buffer using the
 *       appropriate method (e.g., `free()` function).
 */
unsigned char *base64_url_decode(const char *src, size_t len, size_t *out_len);

#endif /* BASE64_H */
