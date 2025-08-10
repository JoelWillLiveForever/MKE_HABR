// MKE_HABR.cpp : Defines the entry point for the application.
//

#include "MKE_HABR.h"

using namespace std;

#if 0
int main()
{
	/*Eigen::SparseMatrix<int> A(5, 5);

	std::vector< Eigen::Triplet<int> > triplets;

	triplets.push_back(Eigen::Triplet<int>(0, 1, 3));
	triplets.push_back(Eigen::Triplet<int>(1, 0, 22));
	triplets.push_back(Eigen::Triplet<int>(2, 1, 5));
	triplets.push_back(Eigen::Triplet<int>(2, 3, 1));
	triplets.push_back(Eigen::Triplet<int>(4, 2, 14));
	triplets.push_back(Eigen::Triplet<int>(4, 4, 8));

	A.setFromTriplets(triplets.begin(), triplets.end());

	A.insert(0, 0);
	std::cout << A;

	A.makeCompressed();

	std::cout << std::endl << A;*/

	Eigen::Matrix<float, 3, 3> m;
	Eigen::Matrix3f m2;
	Eigen::Vector3f v;

	std::cout << m << "\n\n" << v << "\n\n";

	//Fixed size 3x3 matrix of floats
	Eigen::Matrix3f A;
	A << 1, 0, 1,
		 2, 5, 0,
		 1, 1, 2;

	std::cout << "Matrix A:"
		<< std::endl
		<< A
		<< '\n' << std::endl;

	//Access to matrix element [1, 1]:
	std::cout << "A[1, 1]:"
		<< std::endl
		<< A(1, 1)
		<< '\n' << std::endl;

	//Fixed size 3 vector of floats
	Eigen::Vector3f B;
	B << 1, 0, 1;

	std::cout << "Vector B:"
		<< std::endl
		<< B
		<< '\n' << std::endl;

	//Access to vector element [1]:
	std::cout << "B[1]:"
		<< std::endl
		<< B(1)
		<< '\n' << std::endl;

	//Multiplication of vector and matrix
	Eigen::Vector3f C = A * B;
	std::cout << "C = A * B:"
		<< std::endl
		<< C
		<< '\n' << std::endl;

	//Dynamic size matrix of floats
	Eigen::MatrixXf D;
	D.resize(3, 3);

	//Let matrix D be an identity matrix:
	D.setIdentity();

	std::cout << "Matrix D:"
		<< std::endl
		<< D
		<< '\n' << std::endl;

	//Multiplication of matrix and matrix
	Eigen::MatrixXf E = A * D;
	std::cout << "E = A * D:"
		<< std::endl
		<< E
		<< '\n' << std::endl;

	return 0;
}
#else

int nodesCount;								// количество узлов

Eigen::VectorXf nodesX;						// вектор, с x-координатами узлов
Eigen::VectorXf nodesY;						// вектор, с y-координатами узлов

Eigen::VectorXf loads;						// вектор нагрузок

// Простейшая структура, описывающая конечный элемент
struct Element
{
	void CalculateStiffnessMatrix(const Eigen::Matrix3f& D, std::vector<Eigen::Triplet<float>>& triplets);

	Eigen::Matrix<float, 3, 6> B;	// градиентная матрица
	int nodesIds[3];				// индексы узлов, образующих конечный элемент
};

// Оч сложная математика
void Element::CalculateStiffnessMatrix(const Eigen::Matrix3f& D, std::vector<Eigen::Triplet<float>>& triplets)
{
	Eigen::Vector3f x, y;
	x << nodesX[nodesIds[0]], nodesX[nodesIds[1]], nodesX[nodesIds[2]];
	y << nodesY[nodesIds[0]], nodesY[nodesIds[1]], nodesY[nodesIds[2]];

	std::cout << "\n\nnodes_x:\n" << x;
	std::cout << "\n\nnodes_y:\n" << y;

	Eigen::Matrix3f C;
	C << Eigen::Vector3f(1.0f, 1.0f, 1.0f), x, y;
	std::cout << "\n\nC before inverse:\n" << C;

	Eigen::Matrix3f IC = C.inverse();
	std::cout << "\n\nC after inverse:\n" << IC;

	std::cout << "\n\nB:\n" << B;

	for (int i = 0; i < 3; i++)
	{
		B(0, 2 * i + 0) = IC(1, i);
		B(0, 2 * i + 1) = 0.0f;
		B(1, 2 * i + 0) = 0.0f;
		B(1, 2 * i + 1) = IC(2, i);
		B(2, 2 * i + 0) = IC(2, i);
		B(2, 2 * i + 1) = IC(1, i);
	}

	std::cout << "\n\nB:\n" << B;
	std::cout << "\n\n";

	Eigen::Matrix<float, 6, 6> K = B.transpose() * D * B * C.determinant() / 2.0f;

	std::cout << "\n\nK:\n" << K;
	std::cout << "\n\n";

	for (int i = 0; i < 3; i++)
	{
		for (int j = 0; j < 3; j++)
		{
			Eigen::Triplet<float> trplt11(2 * nodesIds[i] + 0, 2 * nodesIds[j] + 0, K(2 * i + 0, 2 * j + 0));
			Eigen::Triplet<float> trplt12(2 * nodesIds[i] + 0, 2 * nodesIds[j] + 1, K(2 * i + 0, 2 * j + 1));
			Eigen::Triplet<float> trplt21(2 * nodesIds[i] + 1, 2 * nodesIds[j] + 0, K(2 * i + 1, 2 * j + 0));
			Eigen::Triplet<float> trplt22(2 * nodesIds[i] + 1, 2 * nodesIds[j] + 1, K(2 * i + 1, 2 * j + 1));

			triplets.push_back(trplt11);
			triplets.push_back(trplt12);
			triplets.push_back(trplt21);
			triplets.push_back(trplt22);
		}
	}
}

// Структура, описывающая закрепления
struct Constraint
{
	enum Type
	{
		UX = 1 << 0,	// ограниечение по X координате
		UY = 1 << 1,	// по Y координате
		UXY = UX | UY	// по обеим координатам
	};
	
	int node;			// индекс узла, для которого применяется ограничение
	Type type;
};

std::vector< Element > elements;			// вектор элементов
std::vector< Constraint > constraints;		// вектор закреплений

void SetConstraints(Eigen::SparseMatrix<float>::InnerIterator& it, int index)
{
	if (it.row() == index || it.col() == index)
	{
		it.valueRef() = it.row() == it.col() ? 1.0f : 0.0f;
	}
}

void ApplyConstraints(Eigen::SparseMatrix<float>& K, const std::vector<Constraint>& constraints)
{
	std::vector<int> indicesToConstraint;

	for (std::vector<Constraint>::const_iterator it = constraints.begin(), end = constraints.end(); it != end; ++it)
	{
		if (it->type & Constraint::UX)
		{
			indicesToConstraint.push_back(2 * it->node + 0);
		}
		if (it->type & Constraint::UY)
		{
			indicesToConstraint.push_back(2 * it->node + 1);
		}
	}

	for (int k = 0; k < K.outerSize(); k++)
	{
		for (Eigen::SparseMatrix<float>::InnerIterator it(K, k); it; ++it)
		{
			for (std::vector<int>::iterator idit = indicesToConstraint.begin(), end = indicesToConstraint.end(); idit != end; ++idit)
			{
				SetConstraints(it, *idit);
			}
		}
	}
}

int main(int argc, char **argv)
{
	if (argc != 3)
	{
		std::cout << "usage: " << argv[0] << " <input file> <output file>\n";
		return 1;
	}

	std::ifstream infile(argv[1]);
	std::ofstream outfile(argv[2]);

	float poissonRatio, youngModulus;
	infile >> poissonRatio >> youngModulus;

	// откуда это взялось
	Eigen::Matrix3f D;
	D <<
		1.0f, poissonRatio, 0.0f,
		poissonRatio, 1.0f, 0.0f,
		0.0f, 0.0f, (1.0f - poissonRatio) / 2.0f;

	D *= youngModulus / (1.0f - pow(poissonRatio, 2.0f));

	// читаем список с координатами узлов из файла
	infile >> nodesCount;
	nodesX.resize(nodesCount);
	nodesY.resize(nodesCount);

	for (int i = 0; i < nodesCount; i++)
	{
		infile >> nodesX[i] >> nodesY[i];
	}
	
	// читаем список элементов из файла
	int elementCount;
	infile >> elementCount;

	for (int i = 0; i < elementCount; i++)
	{
		Element element;
		infile >> element.nodesIds[0] >> element.nodesIds[1] >> element.nodesIds[2];
		element.B.setZero();

		elements.push_back(element);
	}

	// читаем список закреплений из файла
	int constraintCount;
	infile >> constraintCount;

	for (int i = 0; i < constraintCount; i++)
	{
		Constraint constraint;
		int type;
		infile >> constraint.node >> type;
		constraint.type = static_cast<Constraint::Type>(type);
		constraints.push_back(constraint);
	}

	// изменение размернорсти вектора нагрузок и задание его значений
	int loadsCount;
	loads.resize(2 * nodesCount);	// новый размер - это кол-во узлов * 2 (по x и y координатам)
	loads.setZero();					// обнуление

	infile >> loadsCount;

	for (int i = 0; i < loadsCount; i++)
	{
		int node;
		float x, y;
		infile >> node >> x >> y;
		loads[2 * node + 0] = x;
		loads[2 * node + 1] = y;
	}

	// вектор triplets со значениями матриц жёсткости, полученными от каждого элемента
	std::vector<Eigen::Triplet<float>> triplets;
	for (std::vector<Element>::iterator it = elements.begin(); it != elements.end(); ++it)
	{
		it->CalculateStiffnessMatrix(D, triplets);
	}

	// построение глобальной разреженной матрицы из вектора triplets
	Eigen::SparseMatrix<float> globalK(2 * nodesCount, 2 * nodesCount);
	globalK.setFromTriplets(triplets.begin(), triplets.end());

	// Закрепления
	ApplyConstraints(globalK, constraints);

	// Решение СЛАУ и вывод результата
	std::cout << "Global stiffness matrix:\n";
	std::cout << static_cast<const Eigen::SparseMatrixBase<Eigen::SparseMatrix<float>>&>(globalK) << std::endl;

	std::cout << "Loads vector:\n" << loads << "\n\n";

	Eigen::SimplicialLDLT<Eigen::SparseMatrix<float>> solver(globalK);

	Eigen::VectorXf displacements = solver.solve(loads);

	std::cout << "Displacements vector:\n" << displacements << "\n";

	outfile << displacements << std::endl;

	// Рассчёт напряжений по Мизесу
	std::cout << "Stresses:\n";

	for (std::vector<Element>::iterator it = elements.begin(), end = elements.end(); it != end; ++it)
	{
		Eigen::Matrix<float, 6, 1> delta;
		delta << displacements.segment<2>(2 * it->nodesIds[0]),
			displacements.segment<2>(2 * it->nodesIds[1]),
			displacements.segment<2>(2 * it->nodesIds[2]);

		Eigen::Vector3f sigma = D * it->B * delta;
		float sigma_mises = sqrt(sigma[0] * sigma[0] - sigma[0] * sigma[1] + sigma[1] * sigma[1] + 3.0f * sigma[2] * sigma[2]);

		std::cout << sigma_mises << std::endl;
		outfile << sigma_mises << std::endl;
	}

	return 0;
}

#endif
