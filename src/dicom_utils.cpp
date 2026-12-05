#include "boost/algorithm/string/classification.hpp"
#include "boost/algorithm/string/split.hpp"
#include "duckdb.hpp" // IWYU pragma: keep
#include "dcmtk/dcmdata/dcdatset.h"
#include "dcmtk/dcmdata/dcelem.h"
#include "dicom_utils.hpp"

namespace duckdb {

void DuckDBDicomUtils::ParseQueryMatchKeys(const Value &input_query, QueryDicomBindData &bind_data) {
	if (input_query.IsNull()) {
		return;
	}
	const auto &map_elements = ListValue::GetChildren(input_query);
	for (const auto &element : map_elements) {
		if (element.IsNull()) {
			continue;
		}
		const vector<Value> &struct_children = StructValue::GetChildren(element);

		string key = struct_children[0].ToString();
		string val = struct_children[1].ToString();

		const string overrideKey = key + "=" + val;
		bind_data.query.emplace_back(overrideKey.c_str());
	}
}

void DuckDBDicomUtils::ParseQueryRetrieveKeys(const Value &input_query, QueryDicomBindData &bind_data) {
	if (input_query.IsNull()) {
		return;
	}
	const auto &map_elements = ListValue::GetChildren(input_query);
	for (const auto &element : map_elements) {
		if (element.IsNull()) {
			continue;
		}
		const string retrieveKey = StringValue::Get(element);
		bind_data.query.emplace_back(retrieveKey.c_str());
	}
}

void DuckDBDicomUtils::ParseDicomDataset(const string &qr_level, const string &uid, DcmDataset *dset) {
	DcmTag tag;

	vector<string> qr_levels = DuckDBDicomUtils::GetQueryRetrieveLevels();

	if (qr_level == qr_levels[0]) {        // patient
		tag = DcmTag(0x0010, 0x0020);      // PatientID
	} else if (qr_level == qr_levels[1]) { // study
		tag = DcmTag(0x0020, 0x000d);      // StudyInstanceUID
	} else if (qr_level == qr_levels[2]) { // series
		tag = DcmTag(0x0020, 0x000e);      // SeriesInstanceUID
	} else if (qr_level == qr_levels[3]) { // image
		tag = DcmTag(0x0008, 0x0018);      // SOPInstanceUID
	} else {
		throw InvalidInputException("Unknow Query/Retrieve Level " + qr_level);
	}
	DcmElement *elem = DcmItem::newDicomElement(DcmTag(tag));
	if (elem == nullptr) {
		throw InvalidInputException("Cannot create element for tag (%04x,%04x)", tag.getGroup(), tag.getElement());
	}
	if (elem->putString(uid.c_str()).bad()) {
		throw InvalidInputException("Cannot put tag value in element (%04x,%04x)=%s", tag.getGroup(), tag.getElement(),
		                            uid);
	}
	OFCondition cond = dset->insert(elem, OFTrue);
	if (cond.bad()) {
		throw InvalidInputException("Cannot add DICOM element (%04x,%04x)=%s to query dataset", tag.getGroup(),
		                            tag.getElement(), uid);
	}
}

vector<string> DuckDBDicomUtils::GetCharacterSets(DcmDataset *ds) {
	vector<string> all_charsets;

	const char *char_set_ptr = nullptr;
	OFCondition find_char_set = ds->findAndGetString(DcmTagKey(0x0008, 0x0005), char_set_ptr);

	if (find_char_set.good()) {
		string char_set_value(char_set_ptr);

		vector<string> all_charsets_raw;
		boost::split(all_charsets_raw, char_set_value, boost::is_any_of("\\"));

		for (string &enc : all_charsets_raw) {
			if (!enc.empty()) {
				all_charsets.push_back(enc);
			}
		}
	}

	return all_charsets;
}

boost::json::value DuckDBDicomUtils::ParseDicomJson(const std::string &dcm_json) {
	boost::system::error_code ec;
	boost::json::value dsJson = boost::json::parse(dcm_json, ec);
	if (ec) {
		throw InvalidInputException("Parsing of dicom-json string failed: " + ec.message());
	}
	return dsJson;
}

std::vector<std::string> DuckDBDicomUtils::GetTopLevelKeys(const boost::json::value &val) {
	if (!val.is_object()) {
		throw InvalidInputException("No top-level keys found in JSON value.");
	}

	std::vector<std::string> keys;
	for (const auto &kv : val.get_object()) {
		keys.push_back(kv.key());
	}
	return keys;
}

bool DuckDBDicomUtils::IsJsonContentEqual(const boost::json::value &ref, const boost::json::value &input,
                                          const std::string &current_path) {
	boost::system::error_code ec;
	ref.find_pointer(current_path, ec);
	if (ec) {
		throw InvalidInputException("Path " + current_path + " does not exist in input");
	}
	boost::json::value ref_at_pointer = ref.at_pointer(current_path);

	// if the path does not exist at the input, then return False
	input.find_pointer(current_path, ec);
	if (ec) {
		return false;
	}
	return ref.at_pointer(current_path) == input.at_pointer(current_path);
}

void DuckDBDicomUtils::PruneDicomJson(boost::json::value &accumulator, const boost::json::value &input) {
	std::vector<std::string> top_level_keys = GetTopLevelKeys(accumulator);
	for (const auto &k : top_level_keys) {
		bool is_equal = IsJsonContentEqual(accumulator, input, "/" + k);
		if (!is_equal) {
			accumulator.get_object().erase(k);
		}
	}
}

} // namespace duckdb
