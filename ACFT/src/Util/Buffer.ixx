export module ACFT.Buffer;

import <cstring>;
import <type_traits>;

namespace ACFT
{
	export class Buffer
	{
	public:
		explicit Buffer(size_t size)
			: m_Size(size), m_Data(size != 0 ? new char[size] : nullptr)
		{ }

		Buffer(const Buffer&) = delete;
		Buffer& operator=(const Buffer&) = delete;
		Buffer(Buffer&&) = delete;
		Buffer& operator=(Buffer&&) = delete;

		~Buffer()
		{
			delete[] m_Data;
		}

		// Bytes successfully written so far (the serialized record length).
		size_t GetSize() const
		{
			return m_WriteOffset;
		}

		size_t GetMaxSize() const
		{
			return m_Size;
		}

		size_t GetRemainingSize() const
		{
			return m_ReadOffset <= m_Size ? m_Size - m_ReadOffset : 0;
		}

		bool HasReadError() const
		{
			return m_ReadFailed;
		}

		void* GetRawData()
		{
			return m_Data;
		}

		const void* GetRawData() const
		{
			return m_Data;
		}

		void* GetReadPos()
		{
			return m_Data != nullptr ? m_Data + m_ReadOffset : nullptr;
		}

		void* GetWritePos()
		{
			return m_Data != nullptr ? m_Data + m_WriteOffset : nullptr;
		}

		/**
		 * Directly write binary data into the buffer.
		 *
		 * \return Whether the operation is successful. False if the buffer is out of space.
		 */
		template<typename T>
		bool WriteRaw(const T& data)
		{
			static_assert(std::is_trivially_copyable_v<T>, "Buffer::WriteRaw requires a trivially copyable type");
			if (m_WriteOffset > m_Size || sizeof(T) > m_Size - m_WriteOffset)
				return false;

			std::memcpy(m_Data + m_WriteOffset, &data, sizeof(T));
			m_WriteOffset += sizeof(T);
			return true;
		}

		/**
		 * Copy binary data out of the buffer. On an out-of-range read, set the sticky
		 * read-error flag, leave the cursor unchanged and return a value-initialized T.
		 */
		template<typename T>
		T ReadRaw()
		{
			static_assert(std::is_trivially_copyable_v<T>, "Buffer::ReadRaw requires a trivially copyable type");
			T value{};
			if (m_ReadOffset > m_Size || sizeof(T) > m_Size - m_ReadOffset)
			{
				m_ReadFailed = true;
				return value;
			}

			std::memcpy(&value, m_Data + m_ReadOffset, sizeof(T));
			m_ReadOffset += sizeof(T);
			return value;
		}

	private:
		char* m_Data{ nullptr };
		size_t m_Size{ 0 };
		size_t m_WriteOffset{ 0 };
		size_t m_ReadOffset{ 0 };
		bool m_ReadFailed{ false };
	};
}
