# DICOM aggregations

DICOM files tend to be very redundant. For example, each slice file in an image carry all the information concerning
the series and studies. Hence, series- and study-related tags (e.g. `SeriesInstanceUID`, `SeriesDescription`,
`StudyInstanceUID`, `StudyDescription`) are replicated across all slice files. The `dicom` extension provides the
aggregation function `dicom_aggr` to extract the common series or study-level content from a set of DICOM files.

## `dicom_aggr`

From a set of dicom-json entries, extract the common content. For each tag in a group of dicom-json entries, the tag and
its contents are preserved if it is present in all the entries, including any recursive and/or sequence values.

Read DICOM files directly into DuckDB, returning one row per file. Files that can't be read as DICOM get a NULL entry in
the `dicom_content` column.

**Arguments:**

| Argument     | Type   | Description                                                                     | Required |
|--------------|--------|---------------------------------------------------------------------------------|----------|
| `dicom_json` | `JSON` | dicom-json representation corresponding to the common content across the group. | Yes      |

**Examples:**

```sql
-- aggregate files into series
SELECT
	dicom_content->>'$.0020000E.Value[0]' AS series_instance_uid,
	dicom_aggr(dicom_content) AS dicom_series
FROM read_dicom('path/to/dicom_files/**')
GROUP BY 1;

-- aggregate files into studies
SELECT
	dicom_content->>'$.0020000D.Value[0]' AS study_instance_uid,
	dicom_aggr(dicom_content) AS dicom_study
FROM read_dicom('path/to/dicom_files/**')
GROUP BY 1;
```
