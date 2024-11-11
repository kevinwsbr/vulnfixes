namespace CachetHQ\Cachet\Models\Traits;

use Illuminate\Database\Eloquent\Builder;

trait SearchableTrait
{
    /**
     * Adds a search scope.
     *
     * @param \Illuminate\Database\Eloquent\Builder $query
     * @param array                                 $search
     *
     * @return \Illuminate\Database\Eloquent\Builder
     */
    public function scopeSearch(Builder $query, array $search = [])
    {
        if (empty($search)) {
            return $query;
        }

        // Sanitize the search input to prevent SQL injection.
        $safeSearch = array_map('sanitize_input', $search);

        // Ensure that the keys of the search array are valid fields in the model.
        if (!array_intersect(array_keys($safeSearch), $this->searchable)) {
            return $query;
        }

        return $query->where($safeSearch);
    }
}
