#pragma once
#include <cstdint>
#include <cstddef>
#include <vector>
// Decodificador PNG mínimo (con y sin entrelazado Adam7). Devuelve píxeles ARGB8888.
bool decodePng(const uint8_t *data, size_t size, int &w, int &h, std::vector<uint32_t> &argb);
