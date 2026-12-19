#include "gtest/gtest.h"

#include "math/Hash.h"

namespace test
{

TEST(MathHashTest, HashDoubleAcceptsNegativeValues)
{
    EXPECT_EQ(math::hashDouble(-1.0004, 3), math::hashDouble(-1.0001, 3));
    EXPECT_NE(math::hashDouble(-1.0, 3), math::hashDouble(1.0, 3));
}

TEST(MathHashTest, HashAcceptsNegativeComponents)
{
    math::Hash negative;
    negative.addDouble(-2.5, 3);
    negative.addVector3(Vector3(-1, -2, -3), 3);

    math::Hash positive;
    positive.addDouble(2.5, 3);
    positive.addVector3(Vector3(1, 2, 3), 3);

    EXPECT_NE(std::string(negative), std::string(positive));
}

}
