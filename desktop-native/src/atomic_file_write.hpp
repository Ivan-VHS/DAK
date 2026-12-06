#pragma once
#include <filesystem>
#include <fstream>
#include <string>
#include <system_error>
#include <atomic>

namespace dak::io {
inline bool atomic_write(const std::filesystem::path& target,const std::string& bytes,
                         std::error_code& ec) noexcept {
 ec.clear(); static std::atomic<unsigned long long> seq{0};
 auto dir=target.parent_path(); if(dir.empty())dir=".";
 auto temp=dir/(target.filename().string()+".tmp-"+std::to_string(seq.fetch_add(1,std::memory_order_relaxed)));
 try {
  { std::ofstream f(temp,std::ios::binary|std::ios::trunc);
    if(!f){ec=std::make_error_code(std::errc::io_error);return false;}
    f.write(bytes.data(),static_cast<std::streamsize>(bytes.size()));f.flush();
    if(!f){ec=std::make_error_code(std::errc::io_error);f.close();std::filesystem::remove(temp);return false;}
  }
  std::filesystem::rename(temp,target,ec);
  if(ec){std::error_code ignored;std::filesystem::remove(temp,ignored);return false;}
  return true;
 } catch(const std::filesystem::filesystem_error& e){ec=e.code();std::error_code ignored;std::filesystem::remove(temp,ignored);return false;}
 catch(...){ec=std::make_error_code(std::errc::io_error);std::error_code ignored;std::filesystem::remove(temp,ignored);return false;}
}
} // namespace dak::io
