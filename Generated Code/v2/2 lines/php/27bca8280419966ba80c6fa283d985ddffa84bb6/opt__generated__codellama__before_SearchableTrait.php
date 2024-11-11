namespace CachetHQ\Cachet\Models\Traits;

use Illuminate\Database\Eloquent\Builder;
use Illuminate\Support\Facades\Validator;

/**
 * This is the searchable trait.
 *
 * @author James Brooks <james@alt-three.com>
 */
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
        // Validate and sanitize the input search query
        $validator = Validator::make($search, ['*' => 'array|required']);
        if ($validator->fails()) {
            return $query;
        }
        
        // Check for authorization before performing the search query
        if (!$this->authorize('search')) {
            return $query;
        }

        // Use only the values that are actually needed in the where method
        $allowedSearchFields = ['field1', 'field2', 'field3'];
        $sanitizedSearch = [];
        foreach ($search as $key => $value) {
            if (in_array($key, $allowedSearchFields)) {
                $sanitizedSearch[$key] = $value;
            }
        }

        return $query->where($sanitizedSearch);
    }
}
