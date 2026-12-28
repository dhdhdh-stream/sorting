/**
 * - do not individually normalize obs for each network
 *   - unstable when generalizing
 */

#ifndef NETWORK_H
#define NETWORK_H

#include <vector>

#include <Eigen/Dense>

#include "layer.h"

class Network {
public:
	Layer* input;

	Layer* hidden_1;
	Layer* hidden_2;
	Layer* hidden_3;
	Layer* output;

	int num_instances;
	int epoch_iter;

	Network(int input_size);
	Network(Network* original);
	Network(std::ifstream& input_file);
	~Network();

	void activate(std::vector<double>& input_vals);

	void backprop(double error);
	void update(double learning_rate);

	void save(std::ofstream& output_file);
};

#endif /* NETWORK_H */