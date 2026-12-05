#pragma once

#include "duckdb.hpp" // IWYU pragma: keep
#include "dicom_utils.hpp"

namespace duckdb {

struct DicomAggrState {
	boost::json::value *value;
};

struct DicomAggrOperation {
	template <class STATE>
	static void Initialize(STATE &state) {
		state.value = nullptr;
	}

	template <class STATE>
	static void Destroy(STATE &state, AggregateInputData &) {
		delete state.value;
		state.value = nullptr;
	}

	static bool IgnoreNull() {
		return true;
	}

	template <class INPUT_TYPE, class STATE, class OP>
	static void Operation(STATE &state, const INPUT_TYPE &input, AggregateUnaryInput &) {
		boost::json::value input_dcm_json = DuckDBDicomUtils::ParseDicomJson(input.GetString());
		if (!state.value) {
			state.value = new boost::json::value(input_dcm_json);
		} else {
			DuckDBDicomUtils::PruneDicomJson(*state.value, input_dcm_json);
		}
	}

	template <class INPUT_TYPE, class STATE, class OP>
	static void ConstantOperation(STATE &state, const INPUT_TYPE &input, AggregateUnaryInput &, idx_t) {
		boost::json::value input_dcm_json = DuckDBDicomUtils::ParseDicomJson(input.GetString());
		if (!state.value) {
			state.value = new boost::json::value(input_dcm_json);
		} else {
			DuckDBDicomUtils::PruneDicomJson(*state.value, input_dcm_json);
		}
	}

	template <class STATE, class OP>
	static void Combine(const STATE &source, STATE &target, AggregateInputData &) {
		if (!source.value) {
			return;
		}

		if (!target.value) {
			target.value = new boost::json::value(*source.value);
		} else {
			DuckDBDicomUtils::PruneDicomJson(*target.value, *source.value);
		}
	}

	template <class T, class STATE>
	static void Finalize(STATE &state, T &target, AggregateFinalizeData &finalize_data) {
		if (!state.value) {
			finalize_data.ReturnNull();
			return;
		}
		target = StringVector::AddString(finalize_data.result, boost::json::serialize(*state.value));
	}
};

void RegisterDicomAggr(ExtensionLoader &);

} // namespace duckdb
