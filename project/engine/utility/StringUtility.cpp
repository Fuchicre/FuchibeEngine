#include "StringUtility.h"

// string を wstring に変換する関数
std::wstring StringUtility::ConvertString(const std::string& str) {

	if (str.empty()) {
		return std::wstring();
	}

	// 変換後のバッファサイズを計算する
	auto sizeNeeded = MultiByteToWideChar(CP_UTF8, 0, reinterpret_cast<const char*>(&str[0]), static_cast<int>(str.size()), nullptr, 0);
	if (sizeNeeded == 0) {
		return std::wstring();
	}

	// UTF-8文字列をワイド文字列へ変換する
	std::wstring result(sizeNeeded, 0);
	MultiByteToWideChar(CP_UTF8, 0, reinterpret_cast<const char*>(&str[0]), static_cast<int>(str.size()), &result[0], sizeNeeded);
	return result;
}

// wstring を string に変換する関数
std::string StringUtility::ConvertString(const std::wstring& str) {

	if (str.empty()) {
		return std::string();
	}

	// 変換後のバッファサイズを計算する
	auto sizeNeeded = WideCharToMultiByte(CP_UTF8, 0, str.data(), static_cast<int>(str.size()), nullptr, 0, nullptr, nullptr);
	if (sizeNeeded == 0) {
		return std::string();
	}

	// ワイド文字列をUTF-8文字列へ変換する
	std::string result(sizeNeeded, 0);
	WideCharToMultiByte(CP_UTF8, 0, str.data(), static_cast<int>(str.size()), result.data(), sizeNeeded, nullptr, nullptr);
	return result;
}