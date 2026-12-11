#pragma once

#include<iostream>
#include<string>
#include<vector>
#include <cstdint>
#include <cstring>
#include <limits>
#include <chrono>
#include <thread>
#include <memory>

namespace mini_db
{

constexpr uint32_t InvalidPageId =  std::numeric_limits<uint32_t>::max();
constexpr uint32_t InvalidSlotId =  std::numeric_limits<uint32_t>::max();

struct RecordId
{
    uint32_t page_id = InvalidPageId;
    uint32_t slot_id = InvalidSlotId;

    bool operator==(const RecordId& other) const
    {
        return page_id == other.page_id && slot_id == other.slot_id;
    }

    bool operator!=(const RecordId& other) const
    {
        return !(*this == other);
    }
};
/*
@提示: 将数据库逻辑类型，以变量值的形式传递,变量类型是DataType,底层类型是uint8_t
*/
enum class DataType : std::uint8_t
{
    Boolean,
    Int32,
    Int64,
    Float,
    Double,
    Char64,
 //   Varchar,
    Blob
};
enum class SerializeDirection
{
    ToDisk = 0, FromDisk
};

} // namespace mini_db


