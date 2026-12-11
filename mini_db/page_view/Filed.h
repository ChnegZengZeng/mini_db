#pragma once

namespace mini_db {

	struct Filed
	{
		uint16_t field_name_len_;
		std::string field_name_;
		DataType data_type_;
		uint32_t data_len_;
		uint8_t order_;
		bool nullable_;
		uint8_t flag_; // 精度/scale等扩展位
		char desc_[128];
	};

}
