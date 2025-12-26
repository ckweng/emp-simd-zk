#pragma once

#include <vector>
#include "batch-zk/zk_fps_exec.h"
#include "batch-zk/prover_zk_fps_exec.h"
#include "batch-zk/verifier_zk_fps_exec.h"

class IntFps {
public:
    std::vector<uint64_t> value;

	IntFps() {}

	IntFps(IntFps *obj) {
		this->value = std::vector<uint64_t>(obj->value);
	}

	IntFps(uint64_t *input, int party = PUBLIC) {
		if(party == PUBLIC) {
			ZKFpsExec::zk_fps_exec->feed_public_value(value, input);
		} else {
			ZKFpsExec::zk_fps_exec->feed(value, input);
		}
	}

	void reveal(uint64_t *out) {
		ZKFpsExec::zk_fps_exec->reveal(out, this->value);
	}

	bool reveal_expect(uint64_t *expect) {
		ZKFpsExec::zk_fps_exec->reveal_check(expect, value);
		return true;
	}

	void reveal_zero() {
		ZKFpsExec::zk_fps_exec->reveal_check_zero(value);
	}

	IntFps operator+(const IntFps& rhs) const {
		IntFps res(*this);
		ZKFpsExec::zk_fps_exec->add_gate(res.value, this->value, rhs.value);
		return res;
	}

	IntFps operator+(const uint64_t& rhs) const {
		IntFps res(*this);
		ZKFpsExec::zk_fps_exec->add_const_gate(res.value, this->value, rhs);
		return res;
	}

	IntFps operator*(const IntFps& rhs) const {
		IntFps res(*this);
		ZKFpsExec::zk_fps_exec->mul_gate(res.value, this->value, rhs.value);
		return res;
	}

	IntFps operator*(const uint64_t& rhs) const {
		IntFps res(*this);
		ZKFpsExec::zk_fps_exec->mul_const_gate(res.value, this->value, rhs);
		return res;
	}

	IntFps negate() {
		IntFps res(*this);
		ZKFpsExec::zk_fps_exec->negate_gate(res.value, this->value);
		return res;
	}
};
