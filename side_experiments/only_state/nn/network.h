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
	Layer* state_input;

	Layer* input;

	Layer* hidden_1;
	Layer* hidden_2;
	Layer* hidden_3;
	Layer* output;

	int num_instances;
	int epoch_iter;

	Network(int num_states,
			int input_size);
	Network(Network* original);
	Network(std::ifstream& input_file);
	~Network();

	void activate(Eigen::VectorXf& state_vals,
				  std::vector<double>& input_vals);

	void init_backprop(double error,
					   double& hidden_1_average_max_update,
					   double& hidden_2_average_max_update,
					   double& hidden_3_average_max_update,
					   double& output_average_max_update);

	void backprop(double error);
	void update(double learning_rate);

	void save(std::ofstream& output_file);
};

#endif /* NETWORK_H */