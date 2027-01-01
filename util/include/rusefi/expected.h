/**
 * @file    expected.h
 * @brief This utility class provides a way for a function to accept or return a value that may be invalid.
 * 
 * For example, suppose there needs to be a solution for prevention of divide by zero.  One could write this function:
 * 
 * expected<int> my_divide(int num, int denom) {
 *     if (denom == 0) return unexpected;
 *     return num / denom;
 * }
 *
 * todo: how does this compare to std::optional?
 *
 * @date April 18, 2020
 * @author Matthew Kennedy, (c) 2020
 */

#pragma once

#include <type_traits>

// Lets the firmware check at compile time that it has the GCC 15+ fix in setCode() below
#define EXPECTED_ERROR_KEEPS_VALUE_ZEROED 1

struct unexpected_t {};

enum class UnexpectedCode : char {
	Unknown = 0,

	// Too much time has passed
	Timeout,

	// The decoded value was impossibly high/low
	High,
	Low,

	// An inconsistency was detected using multiple sources of information
	Inconsistent,

	// A value is unavailable due to configuration
	Configuration,
};
template <class TValue>
struct expected {
	bool Valid;

	union {
		TValue Value;
		UnexpectedCode Code;
	};

	// Implicit constructor to construct in the invalid state
	// Value{} zeroes the whole union first: initializing only Code would leave
	// the upper bytes of Value indeterminate, and those stale bytes are then
	// COPIED by assignment - an invalidated sensor could print a garbage float
	// through showInfo. Code aliases byte 0, so Unknown stays Unknown.
	constexpr expected(const unexpected_t&) : Valid(false), Value{} {
		setCode(UnexpectedCode::Unknown);
	}

	constexpr expected(UnexpectedCode code) : Valid(false), Value{} {
		setCode(code);
	}

	// Implicit constructor to convert from TValue (for valid values, so an expected<T> behaves like a T)
	constexpr expected(TValue validValue)
		: Valid(true)
		, Value(validValue)
	{
	}

	// Implicit conversion operator to bool, so you can do things like if (myResult) { ... }
	constexpr explicit operator bool() const {
		return Valid;
	}

	// Easy default value handling
	constexpr TValue value_or(TValue valueIfInvalid) const {
		return Valid ? Value : valueIfInvalid;
	}

	bool operator ==(const expected<TValue>& other) const {
		// If validity mismatch, not equal
		if (Valid != other.Valid) {
			return false;
		}
		
		// If both are invalid, they are equal
		if (!Valid && !other.Valid) {
			return true;
		}

		// Both are guaranteed valid - simply compare values
		return Value == other.Value;
	}

private:
	// Not a plain "Code = code": that makes Code the active member of the union, which ends the
	// lifetime of Value. GCC 15 then drops the zeroing of Value as a dead store, and the other
	// bytes are stale again. Writing the byte into Value keeps Value, zeroed, as the active member.
	constexpr void setCode(UnexpectedCode code) {
		if (std::is_constant_evaluated()) {
			Code = code;
		} else {
			static_assert(sizeof(UnexpectedCode) <= sizeof(TValue));
			__builtin_memcpy(static_cast<void*>(&Value), &code, sizeof(code));
		}
	}
};

constexpr unexpected_t unexpected{};
