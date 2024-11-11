Here are the key changes and improvements I would suggest for this code:

1. Remove unused functions and dead code to reduce the overall size and complexity.

2. Use consistent naming conventions throughout (e.g. snake_case or camelCase).

3. Add more error checking and handling, especially for memory allocations.

4. Use const correctness where appropriate for function parameters.

5. Consider breaking up very large functions into smaller, more focused ones.

6. Add more comments to explain complex logic or algorithms.

7. Use safer string handling functions like snprintf instead of sprintf.

8. Remove duplicate code by refactoring common functionality into helper functions.

9. Use size_t for sizes and lengths instead of ut32/ut64 where appropriate.

10. Consider using a logging library instead of printf/eprintf for debug output.

11. Use enum types instead of #define constants where possible.

12. Add unit tests for critical functions.

13. Use static analysis tools to catch potential bugs and style issues.

14. Consider using more modern C features if targeting C11 or later.

15. Review memory management to ensure all allocations are properly freed.

The code overall seems to implement a Java class file parser and analyzer. Cleaning it up and improving the structure would make it more maintainable and extendable. Let me know if you would like me to elaborate on any specific areas.