#pragma once
// Branchless BGR to HSV for one pixel, in OpenCV's 8-bit ranges: H 0-179, S and V 0-255.
// Kept free of OpenCV so it can be tested on its own.

inline void bgr_to_hsv_pixel(const unsigned char bgr[3], unsigned char hsv[3])
{
	//Felt motivated to do a branchless HSV calculation, was a fun optimization problem to do
	const float b = bgr[0] / 255.0f;
	const float g = bgr[1] / 255.0f;
	const float r = bgr[2] / 255.0f;

	//Branchless max check
	unsigned char idx = (r >= g && r >= b) + ((g <= r || g >= b) && (b <= r || b <= g));
	const float value = bgr[idx] / 255.0f;
	const unsigned char value_index = idx;

	//Branchless min check
	idx = (r <= g && r <= b) + ((g >= r || g <= b) && (b >= r || b >= g));
	const float min_val = bgr[idx] / 255.0f;

	//Branchless Saturation Calculation
	float saturation = (value - min_val) * (value != 0); //Set to 0 if value == 0
	saturation /= (value + (value == 0)); //Since previous step makes it 0 all we need to do is divide by 1 if saturation = 0

	//Branchless Color channel selection for hue calculation
	const unsigned char hue_idx1 = (value_index == 0 || value_index == 2) + (value_index == 0);
	const unsigned char hue_idx2 = (value_index == 1 || value_index == 0) + (value_index == 1);

	//Gray (r == g == b) has no hue: the spread is 0, and 0 / 0 is NaN.
	//Same trick as saturation: divide by 1 instead, then zero the hue.
	const float spread = value - min_val;
	float hue = (240 - (120 * value_index)) + (60.0 * ((bgr[hue_idx1] / 255.0) - (bgr[hue_idx2] / 255.0))) / (spread + (spread == 0));
	hue *= (spread != 0);

	hsv[0] = static_cast<unsigned char>((hue + (360 * (hue < 0))) / 2.0);
	hsv[1] = static_cast<unsigned char>(saturation * 255);
	hsv[2] = static_cast<unsigned char>(value * 255);
}
