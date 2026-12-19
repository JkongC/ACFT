module;

#include <mutex>
#include <fstream>
#include <limits>
#include <system_error>

module ACFT.DataFormat;

import Log;

namespace ACFT::DataFormat
{	
	Ref<ObjDataFile> ObjDataFile::Open(const std::filesystem::path& file)
	{
		Ref<ObjDataFile> data_file = MakeRef<ObjDataFile>(file);
		if (!data_file->IsOpen())
			return nullptr;
		return data_file;
	}

	bool ObjDataFile::IsOpen() const
	{
		return m_FStream.is_open() && m_FStream.good();
	}
	
	ObjDataFile::ObjDataFile(const std::filesystem::path& file)
		: m_Path(file)
	{	
		// std::ofstream can't create the file if its directory doesn't exist.
		// Check if the directory exists, otherwise create it.
		std::error_code ec;
		if (file.has_parent_path() && !std::filesystem::exists(file.parent_path(), ec))
		{
			std::filesystem::create_directories(file.parent_path(), ec);
			if (ec)
			{
				ACFT_LOG_WARN("Failed to create the directory for \"{}\": {}", file.string(), ec.message());
				return;
			}
		}
		
		// std::fstream can't create a new file if using std::ios::in.
		// Thus I use std::ofstream to create if the file doesn't exist.
		if (!std::filesystem::exists(file, ec))
		{
			std::ofstream creator(file, std::ios::out | std::ios::binary);
			if (!creator)
			{
				ACFT_LOG_WARN("Failed to create the data file \"{}\"!", file.string());
				return;
			}
		}

		m_FStream.open(file, std::ios::binary | std::ios::out | std::ios::in);
		if (!m_FStream)
		{
			ACFT_LOG_WARN("Failed to load file \"{}\"!", file.string());
			return;
		}

		m_FStream.seekg(0);
		m_FStream.seekp(0);
		if (!m_FStream)
		{
			ACFT_LOG_WARN("Failed to position the data file \"{}\"!", file.string());
			m_FStream.close();
		}
	}

	ObjDataFile::~ObjDataFile()
	{
		m_FStream.close();
	}

	Ref<Buffer> ObjDataFile::ReadObj()
	{
		std::lock_guard<std::mutex> lock(m_Mtx);
		if (!m_FStream.is_open())
		{
			ACFT_LOG_WARN("[ObjDataFile] Trying to read from a file that was not opened!");
			return nullptr;
		}
		
		size_t size = 0;
		if (!m_FStream.read(reinterpret_cast<char*>(&size), sizeof(size_t)))
		{
			ACFT_LOG_WARN("[ObjDataFile] \"{}\" has no complete record header.", m_Path.string());
			return nullptr;
		}

		const std::streampos data_start = m_FStream.tellg();
		m_FStream.seekg(0, std::ios::end);
		const std::streampos end_pos = m_FStream.tellg();
		m_FStream.seekg(data_start, std::ios::beg);
		if (data_start == std::streampos(-1) || end_pos == std::streampos(-1) || end_pos < data_start || !m_FStream)
		{
			ACFT_LOG_WARN("[ObjDataFile] \"{}\" has an invalid record header or file position.", m_Path.string());
			return nullptr;
		}

		const auto remaining = static_cast<unsigned long long>(end_pos - data_start);
		if (static_cast<unsigned long long>(size) > remaining
			|| size > static_cast<size_t>(std::numeric_limits<std::streamsize>::max()))
		{
			ACFT_LOG_WARN("[ObjDataFile] \"{}\": record claims {} bytes but only {} bytes remain.",
				m_Path.string(), size, remaining);
			return nullptr;
		}

		Ref<Buffer> buffer = MakeRef<Buffer>(size);
		if (size != 0)
		{
			m_FStream.read(reinterpret_cast<char*>(buffer->GetRawData()), static_cast<std::streamsize>(size));
			if (m_FStream.gcount() != static_cast<std::streamsize>(size))
			{
				ACFT_LOG_WARN("[ObjDataFile] \"{}\": short read for a {} byte record (got {} bytes).",
					m_Path.string(), size, m_FStream.gcount());
				return nullptr;
			}
		}

		return buffer;
	}

	void ObjDataFile::WriteObj(Ref<Buffer> data)
	{
		std::lock_guard<std::mutex> lock(m_Mtx);
		if (!m_FStream.is_open() || !data)
		{
			ACFT_LOG_WARN("[ObjDataFile] Trying to write to an invalid file buffer!");
			return;
		}
		
		size_t size = data->GetSize();
		m_FStream.write(reinterpret_cast<char*>(&size), sizeof(size_t));
		if (size != 0)
			m_FStream.write(reinterpret_cast<char*>(data->GetRawData()), static_cast<std::streamsize>(size));

		if (!m_FStream)
			ACFT_LOG_WARN("[ObjDataFile] Failed to write the record to \"{}\"!", m_Path.string());
	}

	bool ObjDataFile::IsReadable()
	{
		std::lock_guard<std::mutex> lock(m_Mtx);
		if (!m_FStream.is_open() || m_FStream.bad())
			return false;

		const auto state = m_FStream.rdstate();
		if (m_FStream.peek() != std::char_traits<char>::eof())
			return true;

		// peek() sets eofbit at EOF. Restore the state from before this query so
		// IsReadable() does not block a later WriteObj on the same object (SER-02).
		m_FStream.clear(state);
		return false;
	}

	void ObjDataFile::Clear()
	{
		std::lock_guard<std::mutex> lock(m_Mtx);
		if (m_FStream.is_open())
			m_FStream.close();
		m_FStream.clear();
		m_FStream.open(m_Path, std::ios::binary | std::ios::out | std::ios::in | std::ios::trunc);
		if (!m_FStream)
		{
			ACFT_LOG_WARN("[ObjDataFile] Failed to clear \"{}\"!", m_Path.string());
			return;
		}
		m_FStream.seekg(0);
		m_FStream.seekp(0);
	}
}
