#pragma once

#include <filesystem>
#include <fstream>
#include <string>
#include <system_error>
#ifdef _WIN32
#include <windows.h>
#endif

namespace rmgxr::capture_file {
namespace fs=std::filesystem;

inline bool PublishNoReplace(const fs::path& from,const fs::path& to,std::error_code& error)
{
#ifdef _WIN32
    if (MoveFileExW(from.c_str(),to.c_str(),0)) { error.clear(); return true; }
    const auto code=GetLastError();
    if (code==ERROR_ALREADY_EXISTS||code==ERROR_FILE_EXISTS)
        error=std::make_error_code(std::errc::file_exists);
    else
        error={static_cast<int>(code),std::system_category()};
    return false;
#else
    // Atomic publish without overwriting another writer's output. The
    // temporary name is removed by Cleanup, leaving the final link intact.
    fs::create_hard_link(from,to,error);
    return !error;
#endif
}

template<class Writer>
bool PublishComplete(const fs::path& directory,const std::string& stem,const std::string& suffix,
                     Writer writer,fs::path& published,std::error_code& error)
{
    published.clear();
    if(directory.empty()) { error=std::make_error_code(std::errc::invalid_argument);return false; }
    fs::create_directories(directory,error);
    if(error)return false;

    fs::path staging;
    // A directory creation is a cross-process exclusive claim. Unknown stale
    // temporary directories from interrupted sessions are left untouched.
    for(unsigned i=0;i<1024;++i){
        const auto temp=directory/(".rmgxr-capture-"+stem+"-"+std::to_string(i)+".tmp");
        if(fs::create_directory(temp,error)){staging=temp;break;}
        if(error&&error!=std::errc::file_exists)return false;
        error.clear();
    }
    if(staging.empty()){error=std::make_error_code(std::errc::file_exists);return false;}
    const auto pending=staging/"report.part";
    struct Cleanup {
        const fs::path& pending;const fs::path& staging;
        ~Cleanup(){std::error_code ignored;fs::remove(pending,ignored);fs::remove(staging,ignored);}
    } cleanup{pending,staging};

    // Retain the original text stream mode, including CRLF output on Windows.
    std::ofstream stream(pending, std::ios::out|std::ios::trunc);
    if(!stream.is_open()){error=std::make_error_code(std::errc::io_error);return false;}
    writer(stream);
    stream.close();
    if(!stream){error=std::make_error_code(std::errc::io_error);return false;}
    for(unsigned i=0;i<1024;++i){
        const auto final=directory/(stem+(i?"-"+std::to_string(i):std::string())+suffix);
        if(PublishNoReplace(pending,final,error)){published=final;return true;}
        if(error!=std::errc::file_exists)return false;
    }
    return false;
}
}
