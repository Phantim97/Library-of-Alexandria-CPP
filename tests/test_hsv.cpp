#include <algorithm>
#include <cmath>

#include "hsv_pixel.h"
#include "test.h"

// HSV from the textbook formula, in OpenCV's 8-bit ranges but not rounded.
struct Hsv
{
	double h, s, v;
};

static Hsv reference(const int b, const int g, const int r)
{
	const double bf = b / 255.0, gf = g / 255.0, rf = r / 255.0;
	const double v = std::max({rf, gf, bf});
	const double mn = std::min({rf, gf, bf});
	const double d = v - mn;
	const double s = v == 0 ? 0 : d / v;
	double h = 0;
	if (d != 0)
	{
		if (v == rf)
		{
			h = 60 * (gf - bf) / d;
		}
		else if (v == gf)
		{
			h = 120 + 60 * (bf - rf) / d;
		}
		else
		{
			h = 240 + 60 * (rf - gf) / d;
		}
	}
	if (h < 0)
	{
		h += 360;
	}
	return {h / 2, s * 255, v * 255};
}

// The pixel code truncates, so each channel may sit up to 1 below the exact value.
static bool matches(const int b, const int g, const int r)
{
	const unsigned char bgr[3] = {static_cast<unsigned char>(b), static_cast<unsigned char>(g), static_cast<unsigned char>(r)};
	unsigned char hsv[3];
	bgr_to_hsv_pixel(bgr, hsv);
	const Hsv ref = reference(b, g, r);
	const auto close = [](const double got, const double want) { return got <= want + 1e-3 && got >= want - 1 - 1e-3; };
	return close(hsv[0], ref.h) && close(hsv[1], ref.s) && close(hsv[2], ref.v);
}

TEST(gray_has_no_hue_or_saturation)
{
	for (const int level : {0, 1, 128, 254, 255})
	{
		const unsigned char bgr[3] = {static_cast<unsigned char>(level), static_cast<unsigned char>(level), static_cast<unsigned char>(level)};
		unsigned char hsv[3] = {99, 99, 99};
		bgr_to_hsv_pixel(bgr, hsv);
		CHECK(hsv[0] == 0);
		CHECK(hsv[1] == 0);
		CHECK(hsv[2] == level);
	}
}

TEST(primary_colors)
{
	// OpenCV halves the hue: red 0, green 60, blue 120.
	unsigned char hsv[3];
	const unsigned char red[3] = {0, 0, 255}, green[3] = {0, 255, 0}, blue[3] = {255, 0, 0};
	bgr_to_hsv_pixel(red, hsv);
	CHECK(hsv[0] == 0 && hsv[1] == 255 && hsv[2] == 255);
	bgr_to_hsv_pixel(green, hsv);
	CHECK(hsv[0] == 60 && hsv[1] == 255 && hsv[2] == 255);
	bgr_to_hsv_pixel(blue, hsv);
	CHECK(hsv[0] == 120 && hsv[1] == 255 && hsv[2] == 255);
}

TEST(ties_between_channels)
{
	// Two equal maxima, or two equal minima, test the branchless max and min picks.
	CHECK(matches(0, 200, 200));
	CHECK(matches(200, 0, 200));
	CHECK(matches(200, 200, 0));
	CHECK(matches(50, 200, 50));
	CHECK(matches(200, 50, 50));
}

TEST(matches_formula_across_color_grid)
{
	for (int b = 0; b < 256; b += 3)
	{
		for (int g = 0; g < 256; g += 3)
		{
			for (int r = 0; r < 256; r += 3)
			{
				CHECK(matches(b, g, r));
			}
		}
	}
}

int main()
{
	return run_all();
}
