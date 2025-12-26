#include "emp-tool/emp-tool.h"
#include "vole/vole.h"
#include "batch-zk/batch-zk.h"
#include "test/test.h"
#if defined(__linux__)
	#include <sys/time.h>
	#include <sys/resource.h>
#elif defined(__APPLE__)
	#include <unistd.h>
	#include <sys/resource.h>
	#include <mach/mach.h>
#endif

int party, port;
int threads = 4;

void test_protocol(NetIO **ios, int B, int circ_sz) {
    setup_batch_zk_arith(party, B, threads, ios);
    PRG prg;

    uint64_t **input_raw = new uint64_t*[2*circ_sz+2];
    input_raw[0] = new uint64_t[B];
    input_raw[1] = new uint64_t[B];
    rand_field_element(input_raw[0], B);
    rand_field_element(input_raw[1], B);

    IntFps *wires = new IntFps[2*circ_sz+2];

    auto start = clock_start();
    wires[0] = IntFps(input_raw[0], ALICE);
    wires[1] = IntFps(input_raw[1], PUBLIC);

    finish_input_wire_commitment<NetIO>(party);
    double tt = time_from(start);
    std::cout << " |- input wires commitment: " << tt << std::endl;

    uint64_t bytes_sent_start = netio_usage(ios, threads);

    for(int i = 1; i < circ_sz+1; ++i) {
        wires[2*i] = wires[2*i-2] + wires[2*i-1];
        wires[2*i+1] = wires[2*i-1] * wires[2*i];
    }

    finish_mult_gate_commitment<NetIO>(party);

    tt = time_from(start);
    std::cout << " |- multiplication plus checking: " << tt << ", average time per gate: " << tt/circ_sz << ", average time per wire: " << tt/circ_sz/B << ", throughput(mgps): " << (1.0)/(tt/circ_sz/B) << std::endl;

    uint64_t bytes_sent = netio_usage(ios, threads) - bytes_sent_start;
    std::cout << "communication overhead: " << bytes_sent <<
        ", average per gate: " << (double)bytes_sent/circ_sz <<
        ", average per wire: " << (double)bytes_sent/circ_sz/B << std::endl;

    uint64_t *out_wire_val = new uint64_t[B];
    std::cout << "check input mac/pec..." << std::flush;
    wires[0].reveal(out_wire_val);
    wires[1].reveal(out_wire_val);
    std::cout << "correct" << std::endl;
    std::cout << "check output mac/pec..." << std::flush;
    wires[2*circ_sz+1].reveal(out_wire_val);
    std::cout << "correct" << std::endl;

    for(int i = 1; i < circ_sz+1; ++i) {
        input_raw[2*i] = new uint64_t[B];
        input_raw[2*i+1] = new uint64_t[B];
        for(int j = 0; j < B; ++j) {
            input_raw[2*i][j] = add_mod(input_raw[2*i-2][j], input_raw[2*i-1][j]);
            input_raw[2*i+1][j] = mult_mod(input_raw[2*i-1][j], input_raw[2*i][j]);
        }
    }
    for(int j = 0; j < B; ++j) {
        if(input_raw[2*circ_sz+1][j] != out_wire_val[j])
            error("output wire value error\n");
    }
    delete[] out_wire_val;

    final_batch_zk_arith<NetIO>(party);

    delete[] wires;

    for(int i = 0; i < 2*circ_sz; ++i)
        delete[] input_raw[i];
    delete[] input_raw;

}

int main(int argc, char **argv) {
    int log_batch = 8;
    int log_circ_sz = 15;
	if(argc < 5) {
		std::cout << "usage: [binary] PARTY PORT LOG_BATCH NUM_THREADS CIRCUIT_SIZE" << std::endl;
		return -1;
	} else {
		log_batch = atoi(argv[3]);
		threads = atoi(argv[4]);
        log_circ_sz = atoi(argv[5]);
	}

    parse_party_and_port(argv, &party, &port);
    NetIO **ios = new NetIO*[threads];
	for(int i = 0; i < threads; ++i)
		ios[i] = new NetIO(party == ALICE?nullptr:"127.0.0.1",port+i);

    int batch = 1 << log_batch;
    int circ_sz = 1 << log_circ_sz;
    test_protocol(ios, batch, circ_sz);

#if defined(__linux__)
	struct rusage rusage;
	if (!getrusage(RUSAGE_SELF, &rusage))
		std::cout << "[Linux]Peak resident set size: " << (size_t)rusage.ru_maxrss << std::endl;
	else std::cout << "[Linux]Query RSS failed" << std::endl;
#elif defined(__APPLE__)
	struct mach_task_basic_info info;
	mach_msg_type_number_t count = MACH_TASK_BASIC_INFO_COUNT;
	if (task_info(mach_task_self(), MACH_TASK_BASIC_INFO, (task_info_t)&info, &count) == KERN_SUCCESS)
		std::cout << "[Mac]Peak resident set size: " << (size_t)info.resident_size_max << std::endl;
	else std::cout << "[Mac]Query RSS failed" << std::endl;
#endif

    for(int i = 0; i < threads; ++i)
        delete ios[i];
    delete[] ios;

    return 0;
}
