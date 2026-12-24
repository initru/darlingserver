#ifndef _DARLINGSERVER_UTILITY_HPP_
#define _DARLINGSERVER_UTILITY_HPP_

#include <cstddef>

namespace DarlingServer {
	/**
	 * Creates a sealed memfd of `size` bytes that the server keeps mapped read-write at `*mapping`.
	 *
	 * @returns The descriptor, or a negative errno value.
	 */
	int createSharedObject(const char* name, size_t size, unsigned int seals, void** mapping);

	/**
	 * A RAII wrapper for POSIX file descriptors.
	 */
	class FD {
	private:
		int _fd;
	public:
		FD();
		FD(int fd);
		~FD();

		FD(const FD&) = delete;
		FD& operator=(const FD&) = delete;

		FD(FD&& other);
		FD& operator=(FD&& other);

		int fd() const;
		int extract();

		explicit operator bool();
	};
};

#endif // _DARLINGSERVER_UTILITY_HPP_
