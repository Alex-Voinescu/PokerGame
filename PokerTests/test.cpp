#include <gtest/gtest.h>
#include <gmock/gmock.h>

class IPlayerBalance
{
public:
    virtual ~IPlayerBalance() = default;
    virtual int getBalance() const = 0;
};

class MockPlayerBalance : public IPlayerBalance
{
public:
    MOCK_METHOD(int, getBalance, (), (const, override));
};

TEST(PlayerBalanceTest, ReturnsExpectedBalance)
{
    MockPlayerBalance mockBalance;

    EXPECT_CALL(mockBalance, getBalance())
        .Times(1)
        .WillOnce(::testing::Return(250));

    EXPECT_EQ(mockBalance.getBalance(), 250);
}

int main(int argc, char** argv)
{
    ::testing::InitGoogleTest(&argc, argv);
    return RUN_ALL_TESTS();
}