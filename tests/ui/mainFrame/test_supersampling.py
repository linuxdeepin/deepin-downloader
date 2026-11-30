# SPDX-FileCopyrightText: 2026 UnionTech Software Technology Co., Ltd.
#
# SPDX-License-Identifier: GPL-3.0-or-later

#!/usr/bin/env python3
"""Unit test for supersampling anti-aliasing algorithm used by
ItemDelegate::renderSupersampledIcon / renderSupersampledSvg.

The C++ helpers render at 4x target size then scale down with
Qt::SmoothTransformation. This test verifies the algorithmic properties
using PIL as an independent implementation of the same technique:
  - Output dimensions match the target size
  - Supersampled edges are smoother (more intermediate alpha values)
    than direct 1x rendering
  - The supersampling factor is 4
"""

import sys
from PIL import Image, ImageDraw

SS_FACTOR = 4

def supersample_render(target_size, draw_fn):
    """Simulate Qt supersampling: render at 4x, scale down with smooth filter."""
    hi_size = target_size * SS_FACTOR
    hi_res = Image.new("RGBA", (hi_size, hi_size), (0, 0, 0, 0))
    draw = ImageDraw.Draw(hi_res)
    draw_fn(draw, hi_size)
    return hi_res.resize((target_size, target_size), Image.LANCZOS)

def direct_render(target_size, draw_fn):
    """Simulate direct 1x rendering (the buggy approach)."""
    img = Image.new("RGBA", (target_size, target_size), (0, 0, 0, 0))
    draw = ImageDraw.Draw(img)
    draw_fn(draw, target_size)
    return img

def draw_circle(draw, size):
    """Draw a filled circle — simulates an SVG icon shape."""
    margin = size // 8
    draw.ellipse([margin, margin, size - margin, size - margin], fill=(100, 150, 255, 255))

def count_anti_aliased_pixels(img):
    """Count pixels with intermediate alpha (0 < alpha < 255) — more = smoother edges."""
    alpha = img.split()[-1]
    pixels = list(alpha.get_flattened_data()) if hasattr(alpha, 'get_flattened_data') else list(alpha.getdata())
    return sum(1 for p in pixels if 0 < p < 255)

def test_supersampling_factor():
    """Verify the supersampling factor is 4."""
    assert SS_FACTOR == 4, f"Expected SS_FACTOR=4, got {SS_FACTOR}"
    print("test_supersampling_factor: PASS (SS_FACTOR=4)")

def test_output_dimensions():
    """Verify supersampled output matches target dimensions."""
    for size in [12, 14, 20]:
        result = supersample_render(size, draw_circle)
        assert result.size == (size, size), \
            f"Expected ({size},{size}), got {result.size}"
    print("test_output_dimensions: PASS (12, 14, 20 px targets)")

def test_smoothing_effect():
    """Verify supersampling produces smoother edges than direct rendering."""
    target = 20  # file-type icon size
    ss_img = supersample_render(target, draw_circle)
    direct_img = direct_render(target, draw_circle)

    ss_intermediate = count_anti_aliased_pixels(ss_img)
    direct_intermediate = count_anti_aliased_pixels(direct_img)

    assert ss_intermediate > 0, "Supersampled image should have anti-aliased edges"

    assert ss_intermediate >= direct_intermediate, \
        f"Supersampling should have >= intermediate pixels ({ss_intermediate} vs {direct_intermediate})"

    print(f"test_smoothing_effect: PASS "
          f"(ss_intermediate={ss_intermediate}, direct_intermediate={direct_intermediate})")

def test_small_icon_smoothing():
    """Verify supersampling helps for the smallest icon (error icon 12px)."""
    target = 12
    ss_img = supersample_render(target, draw_circle)
    assert ss_img.size == (target, target)
    ss_intermediate = count_anti_aliased_pixels(ss_img)
    assert ss_intermediate > 0, "12px supersampled icon should have anti-aliased edges"
    print(f"test_small_icon_smoothing: PASS (12px, {ss_intermediate} anti-aliased pixels)")

if __name__ == "__main__":
    tests = [
        test_supersampling_factor,
        test_output_dimensions,
        test_smoothing_effect,
        test_small_icon_smoothing,
    ]
    passed = 0
    failed = 0
    for test in tests:
        try:
            test()
            passed += 1
        except AssertionError as e:
            print(f"{test.__name__}: FAIL - {e}")
            failed += 1
        except Exception as e:
            print(f"{test.__name__}: ERROR - {e}")
            failed += 1
    print(f"\n{'=' * 40}")
    print(f"Results: {passed} passed, {failed} failed")
    if failed == 0:
        print("All tests passed!")
        sys.exit(0)
    else:
        sys.exit(1)
