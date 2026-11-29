#pragma once

#include <iosfwd>
#include <string>

class Student {
public:
    Student(int id, std::string name, double averageMark);
    int id() const noexcept;
    const std::string& name() const noexcept;
    double averageMark() const noexcept;
    bool operator<(const Student& other) const noexcept;
    bool operator==(const Student& other) const noexcept;
    friend std::ostream& operator<<(std::ostream& output, const Student& student);
private:
    int id_;
    std::string name_;
    double averageMark_;
};
