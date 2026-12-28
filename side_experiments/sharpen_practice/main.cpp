// - have capture window be larger than what is used to predict?
//   - so not dealing with uninitialized values

#include <chrono>
#include <iostream>
#include <map>
#include <thread>
#include <random>

#include "constants.h"
#include "network.h"

using namespace std;

int seed;

default_random_engine generator;

int main(int argc, char* argv[]) {
	cout << "Starting..." << endl;

	seed = (unsigned)time(NULL);
	srand(seed);
	generator.seed(seed);
	cout << "Seed: " << seed << endl;

	Network* predict_network = new Network(2);

	uniform_int_distribution<int> type_2_distribution(0, 2);
	uniform_int_distribution<int> opposite_distribution(0, 2);

	uniform_int_distribution<int> input_distribution(-10, 10);
	for (int iter_index = 0; iter_index < 300000; iter_index++) {
		bool is_type_1 = type_2_distribution(generator) != 0;
		double val_1 = input_distribution(generator);
		double val_2 = input_distribution(generator);
		vector<double> inputs{val_1, val_2};
		double target_val;
		if (is_type_1) {
			target_val = val_1;
		} else {
			target_val = val_2;
		}

		predict_network->activate(inputs);
		double error = target_val - predict_network->output->acti_vals(0);
		predict_network->backprop(error);
		predict_network->epoch_iter++;
		if (predict_network->epoch_iter >= EPOCH_SIZE) {
			predict_network->update(LEARNING_RATE);

			predict_network->epoch_iter = 0;
		}

		if (iter_index % 10000 == 0) {
			cout << iter_index << endl;
		}
	}

	for (int iter_index = 0; iter_index < 10; iter_index++) {
		bool is_type_1 = type_2_distribution(generator) != 0;
		double val_1 = input_distribution(generator);
		double val_2 = input_distribution(generator);
		vector<double> inputs{val_1, val_2};

		predict_network->activate(inputs);

		cout << iter_index << endl;
		cout << "is_type_1: " << is_type_1 << endl;
		cout << "val_1: " << val_1 << endl;
		cout << "val_2: " << val_2 << endl;
		cout << "predict_network->output->acti_vals(0): " << predict_network->output->acti_vals(0) << endl;
		cout << endl;
	}

	Network* choose_1_network = new Network(1);
	Network* choose_2_network = new Network(1);
	for (int iter_index = 0; iter_index < 300000; iter_index++) {
		bool is_type_1 = type_2_distribution(generator) != 0;
		double val_1 = input_distribution(generator);
		double val_2 = input_distribution(generator);
		double val_3 = input_distribution(generator);
		double target_val;
		if (is_type_1) {
			target_val = val_1;
		} else {
			target_val = val_2;
		}

		vector<double> choose_1_inputs{val_1, val_2};
		predict_network->activate(choose_1_inputs);
		double choose_1_error = abs(target_val - predict_network->output->acti_vals(0));

		vector<double> choose_2_inputs{val_2, val_3};
		predict_network->activate(choose_2_inputs);
		double choose_2_error = abs(target_val - predict_network->output->acti_vals(0));

		vector<double> inputs{(double)is_type_1};

		choose_1_network->activate(inputs);
		double error_1 = choose_1_error - choose_1_network->output->acti_vals(0);
		choose_1_network->backprop(error_1);
		choose_1_network->epoch_iter++;
		if (choose_1_network->epoch_iter >= EPOCH_SIZE) {
			choose_1_network->update(LEARNING_RATE);

			choose_1_network->epoch_iter = 0;
		}

		choose_2_network->activate(inputs);
		double error_2 = choose_2_error - choose_2_network->output->acti_vals(0);
		choose_2_network->backprop(error_2);
		choose_2_network->epoch_iter++;
		if (choose_2_network->epoch_iter >= EPOCH_SIZE) {
			choose_2_network->update(LEARNING_RATE);

			choose_2_network->epoch_iter = 0;
		}

		if (iter_index % 10000 == 0) {
			cout << iter_index << endl;
		}
	}

	for (int iter_index = 0; iter_index < 10; iter_index++) {
		bool is_type_1 = type_2_distribution(generator) != 0;
		vector<double> inputs{(double)is_type_1};

		choose_1_network->activate(inputs);
		choose_2_network->activate(inputs);

		cout << iter_index << endl;
		cout << "is_type_1: " << is_type_1 << endl;
		cout << "choose_1_network->output->acti_vals(0): " << choose_1_network->output->acti_vals(0) << endl;
		cout << "choose_2_network->output->acti_vals(0): " << choose_2_network->output->acti_vals(0) << endl;
		cout << endl;
	}

	for (int iter_index = 0; iter_index < 300000; iter_index++) {
		bool is_type_1 = type_2_distribution(generator) != 0;
		double val_1 = input_distribution(generator);
		double val_2 = input_distribution(generator);
		double val_3 = input_distribution(generator);
		double target_val;
		if (is_type_1) {
			target_val = val_1;
		} else {
			target_val = val_2;
		}

		vector<double> choose_inputs{(double)is_type_1};

		choose_1_network->activate(choose_inputs);
		double predict_1 = choose_1_network->output->acti_vals(0);
		choose_2_network->activate(choose_inputs);
		double predict_2 = choose_2_network->output->acti_vals(0);
		if (predict_1 < predict_2) {
			vector<double> choose_1_inputs{val_1, val_2};
			predict_network->activate(choose_1_inputs);
			double error = target_val - predict_network->output->acti_vals(0);
			double choose_1_error = abs(target_val - predict_network->output->acti_vals(0));

			predict_network->backprop(error);
			predict_network->epoch_iter++;
			if (predict_network->epoch_iter >= EPOCH_SIZE) {
				predict_network->update(LEARNING_RATE);

				predict_network->epoch_iter = 0;
			}

			double error_1 = choose_1_error - choose_1_network->output->acti_vals(0);
			choose_1_network->backprop(error_1);
			choose_1_network->epoch_iter++;
			if (choose_1_network->epoch_iter >= EPOCH_SIZE) {
				choose_1_network->update(LEARNING_RATE);

				choose_1_network->epoch_iter = 0;
			}

			if (iter_index % 10000 == 0) {
				cout << iter_index << endl;
				cout << "is_type_1: " << is_type_1 << endl;
				cout << "val_1: " << val_1 << endl;
				cout << "val_2: " << val_2 << endl;
				cout << "val_3: " << val_3 << endl;
				cout << "target_val: " << target_val << endl;
				cout << "predict_1: " << predict_1 << endl;
				cout << "predict_2: " << predict_2 << endl;
				cout << "predict_network->output->acti_vals(0): " << predict_network->output->acti_vals(0) << endl;
				cout << endl;
			}
		} else {
			vector<double> choose_2_inputs{val_2, val_3};
			predict_network->activate(choose_2_inputs);
			double error = target_val - predict_network->output->acti_vals(0);
			double choose_2_error = abs(target_val - predict_network->output->acti_vals(0));

			predict_network->backprop(error);
			predict_network->epoch_iter++;
			if (predict_network->epoch_iter >= EPOCH_SIZE) {
				predict_network->update(LEARNING_RATE);

				predict_network->epoch_iter = 0;
			}

			double error_2 = choose_2_error - choose_2_network->output->acti_vals(0);
			choose_2_network->backprop(error_2);
			choose_2_network->epoch_iter++;
			if (choose_2_network->epoch_iter >= EPOCH_SIZE) {
				choose_2_network->update(LEARNING_RATE);

				choose_2_network->epoch_iter = 0;
			}

			if (iter_index % 10000 == 0) {
				cout << iter_index << endl;
				cout << "is_type_1: " << is_type_1 << endl;
				cout << "val_1: " << val_1 << endl;
				cout << "val_2: " << val_2 << endl;
				cout << "val_3: " << val_3 << endl;
				cout << "target_val: " << target_val << endl;
				cout << "predict_1: " << predict_1 << endl;
				cout << "predict_2: " << predict_2 << endl;
				cout << "predict_network->output->acti_vals(0): " << predict_network->output->acti_vals(0) << endl;
				cout << endl;
			}
		}
	}

	cout << "Done" << endl;
}
