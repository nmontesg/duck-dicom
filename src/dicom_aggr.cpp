#include "duckdb.hpp" // IWYU pragma: keep
#include "duckdb/parser/parsed_data/create_aggregate_function_info.hpp"
#include "dicom_aggr.hpp"

namespace duckdb {

void RegisterDicomAggr(ExtensionLoader &loader) {
	AggregateFunction dicom_aggr_func =
	    AggregateFunction::UnaryAggregate<DicomAggrState, string_t, string_t, DicomAggrOperation>(LogicalType::JSON(),
	                                                                                              LogicalType::JSON());
	dicom_aggr_func.name = Identifier("dicom_aggr");

	CreateAggregateFunctionInfo dicom_aggr_info(dicom_aggr_func);
	FunctionDescription dicom_aggr_desc;
	dicom_aggr_desc.description = "Aggregate dicom-json entries into series or studies by extracting common tags.";
	dicom_aggr_desc.examples = {
	    "SELECT dicom_content->>'$.0020000E.Value[0]' AS series_instance_uid, dicom_aggr(dicom_content) AS "
	    "dicom_series FROM read_dicom('path/to/dcm_files/**') GROUP BY 1",
	    "SELECT dicom_content->>'$.0020000D.Value[0]' AS study_instance_uid, dicom_aggr(dicom_content) AS dicom_study "
	    "FROM read_dicom('path/to/dcm_files/**') GROUP BY 1"};
	dicom_aggr_desc.categories = {"medical"};
	dicom_aggr_info.descriptions.push_back(dicom_aggr_desc);

	loader.RegisterFunction(dicom_aggr_info);
}

} // namespace duckdb
