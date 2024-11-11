
[PYTHON]
from kern import KernParam, KernType

class NSECSharedMemoryInit(KernParam):
    name = "nsec_shared_memory_init"

    def get_params(self) -> list:
        return [
            KernType("uint32_t", "argc"),
            KernType("char **argv"),
            KernType("const struct optee_msg_register_shm_with_size *memref")
        ]
[/PYTHON]
[TESTS]
#include <optee_msg.h>
[CALL_METHOD]
int main(void) {
	struct tee_ta_session *session;
	struct optee_msg_register_shm_with_size shm;
	uint32_t ret_orig;
	TEEC_Result res;

	res = OPTEE_MSG_OPEN_SESSION(0, 1, &ret_orig, &session);
	if (res != TEEC_SUCCESS)
		return -1;

	shm.addr = 0x100000;
	shm.size = 4096;
	OPTEE_MSG_REGISTER_SHM(&ret_orig, session, &shm);

	OPTEE_MSG_CLOSE_SESSION(session);

	return 0;
}
[/TESTS]
