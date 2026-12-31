#pragma once
// Approximate regions based on the VISE telemetry HUD. Only the radio's existing
// coordinates are used, in memory, to choose a local line of dialogue.
//
// Copyright (c) 2026 letilav0 (VISE)
//
// Permission is hereby granted, free of charge, to any person obtaining a copy
// of this software and associated documentation files (the "Software"), to deal
// in the Software without restriction, including without limitation the rights
// to use, copy, modify, merge, publish, distribute, sublicense, and/or sell
// copies of the Software, and to permit persons to whom the Software is
// furnished to do so, subject to the following conditions:
//
// The above copyright notice and this permission notice shall be included in all
// copies or substantial portions of the Software.
//
// THE SOFTWARE IS PROVIDED "AS IS", WITHOUT WARRANTY OF ANY KIND, EXPRESS OR
// IMPLIED, INCLUDING BUT NOT LIMITED TO THE WARRANTIES OF MERCHANTABILITY,
// FITNESS FOR A PARTICULAR PURPOSE AND NONINFRINGEMENT. IN NO EVENT SHALL THE
// AUTHORS OR COPYRIGHT HOLDERS BE LIABLE FOR ANY CLAIM, DAMAGES OR OTHER
// LIABILITY, WHETHER IN AN ACTION OF CONTRACT, TORT OR OTHERWISE, ARISING FROM,
// OUT OF OR IN CONNECTION WITH THE SOFTWARE OR THE USE OR OTHER DEALINGS IN THE
// SOFTWARE.
namespace fm::dj {
inline const char* region(float x, float y) {
    if (!(x >= -10156 && x <= 4712 && y >= -8574 && y <= 10742) || (x == 0 && y == 0)) return "";
    if ((y <= -4600 && x >= -4000) || (x >= 0 && y >= -4600 && y <= 2400)) return "Vice Beach or Keys";
    if (y < -2200) return "South Coast";
    if (x <= -5600) return "Port Gellhorn";
    if (y >= 2400) return "Leonida Highlands";
    return "Vice City";
}
} // namespace fm::dj
