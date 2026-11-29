#include "models/Student.hpp"
#include <cmath>
#include <ostream>
#include <stdexcept>
#include <utility>
#include <tuple>

Student::Student(int id, std::string name, double averageMark)
    : id_(id), name_(std::move(name)), averageMark_(averageMark) {
    if (id_ <= 0 || name_.empty() || !std::isfinite(averageMark_) || averageMark_ < 0 || averageMark_ > 10) {
        throw std::invalid_argument("Invalid student: positive id, name and mark in [0, 10] required");
    }
}

int Student::id() const noexcept { return id_; }
const std::string& Student::name() const noexcept { return name_; }
double Student::averageMark() const noexcept { return averageMark_; }
bool Student::operator<(const Student& other) const noexcept {
    return std::tie(id_, name_, averageMark_) < std::tie(other.id_, other.name_, other.averageMark_);
}
bool Student::operator==(const Student& other) const noexcept {
    return id_ == other.id_ && name_ == other.name_ && averageMark_ == other.averageMark_;
}
std::ostream& operator<<(std::ostream& output, const Student& student) {
    return output << student.id_ << ' ' << student.name_ << ' ' << student.averageMark_;
}
