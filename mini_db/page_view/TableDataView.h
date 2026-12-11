#pragma once
#include "TableSchemaView.h"
#include <functional>
#include <optional>
#include "RecordView.h"

namespace mini_db {

	//table数据页代理: 数据页不会预加载
	struct TableDataView
	{
	public:
		//供调用方填写/读取的一组字段值, 与 TableMeta 字段列表一一对应(默认全 NULL)
		//注意: 不要用 const char* 赋值(会被转成 bool), 请显式构造 std::string
		class Record
		{
		public:
			explicit Record(const TableSchemaView* meta)
				: meta_(meta), values_(meta->Fileds().size()) {
			}

			bool Set(size_t idx, Value v);          // 校验类型/长度/可空
			const Value& Get(size_t idx) const { return values_.at(idx); }
			const std::vector<Value>& Values() const { return values_; }
		private:
			friend struct TableDataView;
			const TableSchemaView* meta_;                 // 不拥有
			std::vector<Value> values_;
		};

	private:
		std::unique_ptr<Page> page_frame_;                // 被代理对象, 磁盘读写由其负责
		uint32_t page_id_;
		std::vector<std::unique_ptr<TableDataRecord>> datas_;
		const TableSchemaView* meta_;                     // 不拥有, 生命周期需长于本对象

		TableDataRecord ToSlotRecord(const Record& rec) const;
		static Record FromSlotRecord(const TableSchemaView* meta, const TableDataRecord& slot);

	public:
		TableDataView(const TableSchemaView* meta)
			: meta_(meta)
		{
		}

		uint32_t Create() 
		{
			page_frame_ = std::make_unique<Page>();
			page_frame_->SetDataFields(&meta_->Fileds());
			return page_frame_->Create(Page::PageType::TableData); 
		}
		bool Decode();
		bool Query(uint32_t page_id, uint32_t record_id);

		Record NewRecord() const { return Record(meta_); }

		//id 为页内 record_id, 页满返回 nullopt
		std::optional<uint32_t> Insert(const TableDataRecord& rec);
		bool Update(const TableDataRecord& rec);
		bool Delete(uint32_t id);
		std::optional<TableDataRecord> Select(uint32_t id) const;

		//当页记录扫描
		void ForEach(const std::function<void(uint32_t, const Record&)>& fn) const;
	};
}
